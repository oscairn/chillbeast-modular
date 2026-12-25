# Oscairn Modular

chillbeast's *Modular* instrument engine, from his KICK firmware fork, as a CLAP instrument (`org.oscairn.modular`) for
[Oscairn](https://github.com/oscairn/oscairn). The engine, its modules and its patches are chillbeast's work
([chillbeast/0700-AAM](https://github.com/chillbeast/0700-AAM)). Why it was ported this way is in Oscairn's
[evaluation](https://github.com/oscairn/oscairn/blob/main/docs/modular-engine-evaluation.md).

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

This makes `build/oscairn-modular.clap`. The first configure downloads [JUCE](https://github.com/juce-framework/JUCE) 9.0.4,
of which it links `juce_core`, `juce_audio_basics` and `juce_data_structures`. On Linux, JUCE's own build tool needs the
FreeType and Fontconfig development packages (`libfreetype-dev libfontconfig1-dev`). It builds with Clang and GCC, not yet
with MSVC.

## What it does

- **Notes:** CLAP notes or MIDI, with velocity, pitch bend (2 semitones either way), mod wheel, polyphonic and channel
  pressure, sustain pedal and all-notes-off. Each event reaches the engine at its sample: the block is rendered in pieces
  between events.
- **Parameters:** the engine's Macro 1 to 8 and Level, and a stepped Preset that loads a factory patch
  ([docs/parameters.md](docs/parameters.md)).
- **State:** the parameter values, the preset and the patch as XML ([docs/patch.md](docs/patch.md)).
- **Not yet:** a patch editor, user presets from Oscairn, native sound contexts, and saying when a voice has ended (the
  engine does not report it).

The engine's 16-sample modulation grid restarts at every render call, so the output changes slightly with the block size
and with where events fall, until that is fixed upstream.

## Upstream

`upstream/` is imported with its history (`git subtree`) from
[chillbeast/0700-AAM](https://github.com/chillbeast/0700-AAM), branch `desktop-build` at
`3598ab49` (v0.1.5), path `Kick/modules/engine/audio_program/instrument/`: `modular/` and
the `mt_instrument_engine.h` interface it implements. AGPL-3.0-or-later; the notices in
the files are authoritative.

Keep `upstream/` unchanged so later versions merge cleanly. Oscairn's code (the CLAP
wrapper, tests) lives beside it, not inside it; offer fixes to chillbeast upstream.
One local change is there so far, to be offered upstream: `PatchDesc::fromTree` keeps at
most 48 modules and 4 effects, so a damaged or crafted patch cannot ask for gigabytes.

To update:

```sh
git clone --single-branch -b desktop-build https://github.com/chillbeast/0700-AAM.git /tmp/modular
cd /tmp/modular
D=Kick/modules/engine/audio_program/instrument
git filter-repo --path $D/mt_instrument_engine.h --path $D/modular/ --path-rename $D/:
cd -   # back to this repository
git subtree pull --prefix=upstream /tmp/modular desktop-build
```

[src/prefix.h](src/prefix.h) supplies what KICK's build included for the upstream files, and [src/compat.cpp](src/compat.cpp)
puts user presets under Oscairn's data directory.

## Release

Bump the version in `CMakeLists.txt` and in the plugin's descriptor (`src/modular.cpp`), commit, then push a tag:

```sh
git tag v0.1.2
git push origin v0.1.2
```

The [release workflow](.github/workflows/release.yml) builds and tests each platform, checks what the files link and makes
a GitHub release holding the `.clap` files, `licenses.tar.gz` and `oscairn-release.json`. It stops if the tag and the two
versions differ. Run it by hand for a dry run, which keeps the files as an artifact. [tools/release/release.conf](tools/release/release.conf)
holds this repository's names.

A new JUCE version also needs its license files copied to `third_party/juce`; the `juce-*` tests compare them.

## Tests

- `modular`: the built plugin in a small host: notes make sound, the same input renders the same output, another preset sounds
  different, a saved state restores the same patch, a damaged one is refused and changes nothing, no parameter event makes a
  state that is refused later, a patch's modules and effects are limited, and rendering makes no denormals and never allocates.
- `docs`: the lists in `docs/` agree with the plugin and the engine. After a change, run
  `WRITE_DOCS=1 build/docs-tests build/oscairn-modular.clap docs`.
- `juce-*`: the license files in `third_party/juce` are those of the JUCE that is linked.

## License

AGPL-3.0-or-later ([LICENSE](LICENSE)); the notices in `upstream/`'s files are authoritative. JUCE's modules are used under the
AGPLv3. Until version 0.1.0 the source was in oscairn/oscairn, under `plugins/modular`.
