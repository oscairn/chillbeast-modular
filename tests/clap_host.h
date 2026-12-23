// SPDX-License-Identifier: AGPL-3.0-or-later
// A small CLAP host for this repository's tests: loads the built plugin's file and calls it as a host does. Built with
// PARAM_TARGET_SPACE set, it registers that event space too (oscairn.param-target).
#pragma once
#include <clap/clap.h>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

inline int failures = 0;
inline void check(bool ok, const std::string& what)
{
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", what.c_str()); ++failures; }
}

using Bytes = std::vector<unsigned char>;
template <class E> Bytes bytesOf(const E& e)
{
    const auto* p = reinterpret_cast<const unsigned char*>(&e);
    return Bytes(p, p + sizeof e);
}
inline Bytes paramEvent(clap_id id, double value, uint32_t time = 0)
{
    clap_event_param_value_t e{};
    e.header = {sizeof e, time, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0};
    e.param_id = id; e.note_id = -1; e.port_index = e.channel = e.key = -1; e.value = value;
    return bytesOf(e);
}
inline Bytes noteEvent(bool on, int key, double velocity, uint32_t time)
{
    clap_event_note_t e{};
    e.header = {sizeof e, time, CLAP_CORE_EVENT_SPACE_ID, uint16_t(on ? CLAP_EVENT_NOTE_ON : CLAP_EVENT_NOTE_OFF), 0};
    e.note_id = -1; e.port_index = 0; e.channel = 0; e.key = int16_t(key); e.velocity = velocity;
    return bytesOf(e);
}
inline Bytes midiEvent(uint8_t status, uint8_t a, uint8_t b, uint32_t time)
{
    clap_event_midi_t e{};
    e.header = {sizeof e, time, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_MIDI, 0};
    e.data[0] = status; e.data[1] = a; e.data[2] = b;
    return bytesOf(e);
}

/// The plugin's file, open for the life of the object.
class Library
{
public:
    explicit Library(const char* path)
    {
#ifdef _WIN32
        handle_ = LoadLibraryA(path);
        entry_ = handle_ ? reinterpret_cast<const clap_plugin_entry_t*>(GetProcAddress(handle_, "clap_entry")) : nullptr;
#else
        handle_ = dlopen(path, RTLD_NOW | RTLD_LOCAL);
        entry_ = handle_ ? static_cast<const clap_plugin_entry_t*>(dlsym(handle_, "clap_entry")) : nullptr;
#endif
        if (!entry_ || !entry_->init(path)) throw std::runtime_error(std::string("cannot load ") + path);
        factory = static_cast<const clap_plugin_factory_t*>(entry_->get_factory(CLAP_PLUGIN_FACTORY_ID));
        if (!factory || factory->get_plugin_count(factory) != 1) throw std::runtime_error("expected one plugin");
        descriptor = factory->get_plugin_descriptor(factory, 0);
    }
    const clap_plugin_factory_t* factory = nullptr;
    const clap_plugin_descriptor_t* descriptor = nullptr;

private:
#ifdef _WIN32
    HMODULE handle_ = nullptr;
#else
    void* handle_ = nullptr;
#endif
    const clap_plugin_entry_t* entry_ = nullptr;
};

/// One active instance. Events go in as bytes, sorted by time, and come out the same way.
class Instance
{
public:
    Instance(const Library& library, double rate, uint32_t maxFrames, bool knowsParamTarget = true) : registers_(knowsParamTarget)
    {
        host_ = {CLAP_VERSION, this, "test", "Oscairn", "", "1",
                 [](const clap_host_t* h, const char* id) -> const void* {
                     return static_cast<Instance*>(h->host_data)->registers_ && !std::strcmp(id, CLAP_EXT_EVENT_REGISTRY) ? registry() : nullptr;
                 },
                 [](const clap_host_t*) {}, [](const clap_host_t*) {},
                 [](const clap_host_t* h) { static_cast<Instance*>(h->host_data)->callback = true; }};
        plugin = library.factory->create_plugin(library.factory, &host_, library.descriptor->id);
        if (!plugin || !plugin->init(plugin)) throw std::runtime_error("the plugin does not start");
        params = static_cast<const clap_plugin_params_t*>(plugin->get_extension(plugin, CLAP_EXT_PARAMS));
        if (!params || !plugin->activate(plugin, rate, 1, maxFrames) || !plugin->start_processing(plugin)) throw std::runtime_error("the plugin does not activate");
        out.reserve(1 << 16); // so that collecting events allocates nothing while a test forbids it
        sizes.reserve(1 << 12);
    }
    ~Instance() { plugin->stop_processing(plugin); plugin->deactivate(plugin); plugin->destroy(plugin); }
    Instance(const Instance&) = delete;
    Instance& operator=(const Instance&) = delete;

    double value(clap_id id) const { double v = NAN; return params->get_value(plugin, id, &v) ? v : NAN; }
    std::string text(clap_id id, double v) const { char t[256]{}; return params->value_to_text(plugin, id, v, t, sizeof t) ? t : "?"; }
    void set(clap_id id, double v)
    {
        const std::vector<Bytes> one{paramEvent(id, v)};
        const auto in = input(one); const auto o = output();
        params->flush(plugin, &in, &o);
    }
    /// Renders one block; the events it sent are then in `events()`.
    bool process(uint32_t frames, const std::vector<Bytes>& events, const clap_event_transport_t* transport, float* left = nullptr, float* right = nullptr)
    {
        out.clear(); sizes.clear();
        const auto in = input(events); const auto o = output();
        float* channels[]{left, right};
        clap_audio_buffer_t audio{}; audio.data32 = channels; audio.channel_count = 2;
        clap_process_t block{};
        block.frames_count = frames; block.transport = transport; block.in_events = &in; block.out_events = &o;
        if (left) { block.audio_outputs = &audio; block.audio_outputs_count = 1; }
        return plugin->process(plugin, &block) != CLAP_PROCESS_ERROR;
    }
    template <class F> void events(F each) const
    {
        size_t at = 0;
        for (const auto n : sizes) { each(reinterpret_cast<const clap_event_header_t*>(out.data() + at)); at += (n + 7) & ~size_t(7); }
    }
    void service() { if (callback) { callback = false; plugin->on_main_thread(plugin); } }

    static constexpr uint16_t targetSpace = 0x4000;
    const clap_plugin_t* plugin = nullptr;
    const clap_plugin_params_t* params = nullptr;
    bool callback = false;

private:
    static const clap_host_event_registry_t* registry()
    {
        static const clap_host_event_registry_t r{[](const clap_host_t*, const char* name, uint16_t* id) {
#ifdef PARAM_TARGET_SPACE
                                                      if (!std::strcmp(name, PARAM_TARGET_SPACE)) { *id = targetSpace; return true; }
#endif
                                                      (void)name; *id = UINT16_MAX; return false;
                                                  }};
        return &r;
    }
    static clap_input_events_t input(const std::vector<Bytes>& events)
    {
        return {const_cast<std::vector<Bytes>*>(&events),
                [](const clap_input_events_t* l) { return uint32_t(static_cast<const std::vector<Bytes>*>(l->ctx)->size()); },
                [](const clap_input_events_t* l, uint32_t i) {
                    return reinterpret_cast<const clap_event_header_t*>((*static_cast<const std::vector<Bytes>*>(l->ctx))[i].data());
                }};
    }
    clap_output_events_t output()
    {
        return {this, [](const clap_output_events_t* l, const clap_event_header_t* e) {
                    auto& self = *static_cast<Instance*>(l->ctx);
                    const size_t at = self.out.size(), room = (e->size + 7) & ~size_t(7);
                    if (at + room > self.out.capacity() || self.sizes.size() == self.sizes.capacity()) return false;
                    self.out.resize(at + room);
                    std::memcpy(self.out.data() + at, e, e->size);
                    self.sizes.push_back(e->size);
                    return true;
                }};
    }
    clap_host_t host_{};
    bool registers_;
    std::vector<unsigned char> out; // each event padded to 8 bytes
    std::vector<uint32_t> sizes;
};

/// The plugin's parameters as docs/parameters.md lists them: a table that the docs test compares with the file.
inline std::string parameterTable(const Library& library)
{
    Instance i(library, 48000, 512);
    std::string t = "| ID | Name | Group | Range | Default | Kind |\n| --- | --- | --- | --- | --- | --- |\n";
    for (uint32_t n = 0; n < i.params->count(i.plugin); ++n)
    {
        clap_param_info_t p{};
        if (!i.params->get_info(i.plugin, n, &p)) throw std::runtime_error("no parameter " + std::to_string(n));
        char row[1024];
        std::snprintf(row, sizeof row, "| %u | %s | %s | %s to %s | %s | %s |\n", p.id, p.name, p.module, i.text(p.id, p.min_value).c_str(),
                      i.text(p.id, p.max_value).c_str(), i.text(p.id, p.default_value).c_str(),
                      p.flags & CLAP_PARAM_IS_READONLY ? "read-only" : p.flags & CLAP_PARAM_IS_STEPPED ? "stepped" : "continuous");
        t += row;
    }
    return t;
}
