// SPDX-License-Identifier: AGPL-3.0-or-later
// docs/parameters.md lists the built plugin's parameters and presets, and docs/patch.md the modules, effects and modulation
// sources a patch can name, with their settings.   docs-tests oscairn-modular.clap DOCS
#include "../src/prefix.h"
#include "clap_host.h"
#include "docs.h"

using namespace mt::modular;

static std::string number(float v) { char t[32]; std::snprintf(t, sizeof t, "%g", double(v)); return t; }

static std::string specs(const std::vector<ModuleSpec>& list)
{
    static const char* const roles[]{"source", "processor", "modulator", "effect"};
    std::string t;
    for (const auto& m : list)
    {
        t += "### " + m.name.toStdString() + " (`" + m.type.toStdString() + "`, " + roles[int(m.role)] + ")\n\n";
        if (m.params.empty()) { t += "No settings.\n\n"; continue; }
        t += "| Setting | Name | Unit | Range | Default | Choices |\n| --- | --- | --- | --- | --- | --- |\n";
        for (const auto& p : m.params)
        {
            std::string choices;
            for (const auto& c : p.choices) choices += (choices.empty() ? "" : ", ") + c.toStdString();
            t += "| `" + p.id.toStdString() + "` | " + p.name.toStdString() + " | " + p.label.toStdString() + " | " + number(p.minValue) + " to " + number(p.maxValue) +
                 (p.curve == Curve::Log ? ", logarithmic" : p.curve == Curve::Steps ? ", whole numbers" : "") + " | " + number(p.defaultValue) + " | " + choices + " |\n";
        }
        t += "\n";
    }
    return t;
}

int main(int argc, char** argv)
{
    if (argc != 3) { std::fprintf(stderr, "usage: %s oscairn-modular.clap docs-folder\n", argv[0]); return 2; }
    try
    {
        const std::string docs = argv[2];
        const Library l(argv[1]);
        std::string presets, sources, arp = "Patterns (`arp`, from 0): ";
        {
            Instance i(l, 48000, 512);
            clap_param_info_t p{};
            i.params->get_info(i.plugin, i.params->count(i.plugin) - 1, &p);
            for (int n = 0; n <= int(p.max_value); ++n) presets += std::to_string(n) + ". " + i.text(p.id, n) + "\n";
        }
        for (int s = 0; s < kNumBuiltinSources; ++s) sources += "- `" + builtinSourceId(s).toStdString() + "`" + (isGlobalSource(s) ? "" : ", per voice") + "\n";
        arp += arpModeNames().joinIntoString(", ").toStdString() + ".\nRates (`arpRate`, from 0): " + arpRateNames().joinIntoString(", ").toStdString() + ".\n";
        bool ok = documented(docs + "/parameters.md", "parameters", parameterTable(l));
        ok &= documented(docs + "/parameters.md", "presets", presets);
        ok &= documented(docs + "/patch.md", "arpeggiator", arp);
        ok &= documented(docs + "/patch.md", "sources", sources);
        ok &= documented(docs + "/patch.md", "modules", specs(getModuleSpecs()));
        ok &= documented(docs + "/patch.md", "effects", specs(getEffectSpecs()));
        return ok ? 0 : 1;
    }
    catch (const std::exception& e) { std::fprintf(stderr, "FAIL: %s\n", e.what()); return 1; }
}
