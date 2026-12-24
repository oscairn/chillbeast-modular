// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The built Oscairn Modular in a small host: it plays, presets change the sound, the same input renders the same output,
// state restores the sound, a damaged state is refused, and rendering does not allocate.
//   modular-tests oscairn-modular.clap
#include "AllocationGuard.h"
#include "clap_host.h"

namespace
{
    // Two seconds of a chord, a bend and a release, at 48 kHz in 256-frame blocks.
    std::vector<float> render(Instance& i)
    {
        constexpr uint32_t frames = 256;
        std::vector<float> l(frames), r(frames), all;
        for (uint32_t block = 0; block < 375; ++block)
        {
            std::vector<Bytes> in;
            if (block == 1) in = {noteEvent(true, 48, .9, 3), noteEvent(true, 55, .7, 3), noteEvent(true, 64, .6, 100)};
            if (block == 100) in = {midiEvent(0xe0, 0, 80, 10)};
            if (block == 200) in = {noteEvent(false, 48, 0, 50), noteEvent(false, 55, 0, 50), noteEvent(false, 64, 0, 50)};
            forbidAllocation = true;
            const bool ok = i.process(frames, in, nullptr, l.data(), r.data());
            forbidAllocation = false;
            check(ok, "process block " + std::to_string(block));
            all.insert(all.end(), l.begin(), l.end()); all.insert(all.end(), r.begin(), r.end());
        }
        return all;
    }
    double energy(const std::vector<float>& x) { double e = 0; for (float v : x) { if (!std::isfinite(v)) return -1; e += double(v) * v; } return e; }

    const clap_plugin_state_t* stateOf(Instance& i) { return static_cast<const clap_plugin_state_t*>(i.plugin->get_extension(i.plugin, CLAP_EXT_STATE)); }
    std::string save(Instance& i)
    {
        std::string bytes;
        const clap_ostream_t to{&bytes, [](const clap_ostream_t* s, const void* p, uint64_t n) -> int64_t {
                                    static_cast<std::string*>(s->ctx)->append(static_cast<const char*>(p), size_t(n)); return int64_t(n); }};
        check(stateOf(i)->save(i.plugin, &to), "the state saves");
        return bytes;
    }
    bool restore(Instance& i, const std::string& bytes)
    {
        struct From { const std::string& bytes; size_t at; } from{bytes, 0};
        const clap_istream_t stream{&from, [](const clap_istream_t* s, void* p, uint64_t n) -> int64_t { // short reads on purpose
                                        auto& f = *static_cast<From*>(s->ctx);
                                        const size_t k = std::min({size_t(n), size_t(7), f.bytes.size() - f.at});
                                        std::memcpy(p, f.bytes.data() + f.at, k); f.at += k; return int64_t(k); }};
        return stateOf(i)->load(i.plugin, &stream);
    }
}

int main(int argc, char** argv)
{
    if (argc != 2) { std::fprintf(stderr, "usage: %s oscairn-modular.clap\n", argv[0]); return 2; }
    try
    {
        constexpr clap_id preset = 100;
        const Library l(argv[1]);
        Instance a(l, 48000, 256), b(l, 48000, 256);
        check(a.params->count(a.plugin) == 10, "eight macros, level and preset");
        const auto first = render(a), again = render(b);
        check(energy(first) > 1, "notes make sound (energy " + std::to_string(energy(first)) + ")");
        check(first == again, "the same input renders the same output");

        check(a.text(preset, 1) != a.text(preset, 0), "presets have names");
        a.set(preset, 1);
        a.service(); // patches change on the main thread
        a.plugin->reset(a.plugin);
        const auto other = render(a);
        check(energy(other) > 1 && other != first, "preset " + a.text(preset, 1) + " sounds different");

        // Two restores sound the same, differ from the default patch and report the saved preset.
        const auto saved = save(a);
        Instance c(l, 48000, 256), d(l, 48000, 256), fresh(l, 48000, 256);
        check(restore(c, saved) && restore(d, saved), "the state restores");
        const auto restored = render(c);
        check(restored == render(d), "restoring the same state twice sounds the same");
        check(restored != render(fresh), "the restored patch is not the default one");
        check(c.value(preset) == 1, "the restored state reports its preset");
        check(save(c) == saved, "a restored state saves as it was");
        for (const auto& bad : {std::string(), std::string("oscairn-modular-1\n"), saved.substr(0, saved.size() / 2), "x" + saved})
            check(!restore(d, bad), "a damaged state is refused");

        // No parameter event makes a state that is refused later.
        for (const double v : {1.5, -3., 1e300, double(NAN), double(INFINITY), -double(INFINITY)})
        {
            Instance e(l, 48000, 256), f(l, 48000, 256);
            for (clap_id id = 0; id < 9; ++id) e.set(id, v);
            e.set(preset, v);
            e.service();
            for (clap_id id = 0; id < 9; ++id) check(e.value(id) >= 0 && e.value(id) <= 1, "a parameter stays in its range after an event of " + std::to_string(v));
            check(restore(f, save(e)), "the state saved after an event of " + std::to_string(v) + " loads");
        }

        // A refused state changes nothing, whichever value is the bad one.
        const auto before = save(fresh);
        check(!restore(fresh, "oscairn-modular-1\n0.5 0.5 0.5 0.5 0.5 0.5 0.5 0.5 7 3\n<MODULAR_PATCH/>\n"), "a value out of range is refused");
        check(save(fresh) == before, "a refused state leaves the plugin as it was");

        // A patch keeps at most the 48 modules and 4 effects an editor can place.
        auto sound = [&](const std::string& patch) {
            Instance i(l, 48000, 256);
            check(restore(i, "oscairn-modular-1\n0 0 0 0 0 0 0 0 0.7 0\n<MODULAR_PATCH voices=\"16\">" + patch + "</MODULAR_PATCH>\n"), "a large patch loads");
            return render(i);
        };
        const std::string osc = "<MODULE id=\"1\" type=\"osc\" col=\"1\"/>", fx = "<FX type=\"fxdelay\" mix=\"0\"/>", wet = "<FX type=\"fxdelay\" slot=\"9\" mix=\"1\"/>";
        std::string silent, dry;
        for (int i = 0; i < 47; ++i) silent += "<MODULE type=\"vca\" gain=\"0\"/>";
        for (int i = 0; i < 3; ++i) dry += fx;
        check(energy(sound(silent + osc)) > 1, "the 48th module plays");
        check(energy(sound(silent + "<MODULE type=\"vca\" gain=\"0\"/>" + osc)) == 0, "the 49th module is left out");
        check(sound(osc + dry + wet) != sound(osc + dry + fx), "the 4th effect plays");
        check(sound(osc + dry + fx + wet) == sound(osc + dry + fx), "the 5th effect is left out");

        // It computes no denormals (a Level this low would make them), and the host's floating-point mode comes back.
        Instance faint(l, 48000, 256);
        faint.set(8, 1e-39);
        int denormal = 0;
        for (const float x : render(faint)) denormal += std::fpclassify(x) == FP_SUBNORMAL;
        check(denormal == 0, std::to_string(denormal) + " denormal samples");
        volatile float tiny = 1e-38f;
        tiny = tiny / 16;
        check(tiny != 0, "the host's floating-point mode is as it was");

        if (!failures) std::printf("modular: energy %.1f, preset %s energy %.1f\n", energy(first), a.text(preset, 1).c_str(), energy(other));
    }
    catch (const std::exception& e) { std::fprintf(stderr, "FAIL: %s\n", e.what()); return 1; }
    return failures ? 1 : 0;
}
