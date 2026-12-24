# Oscairn Modular

Oscairn Modular (`org.oscairn.modular`) is a patchable polyphonic modular synthesizer for Oscairn, based on chillbeast's *Modular* instrument engine ([chillbeast/0700-AAM](https://github.com/chillbeast/0700-AAM)). It plays out of the box with 22 factory patches and eight performance macros.

## How it plays

- **Polyphony & voicing** — up to 16 voices in poly, mono, or legato mode, with glide in the two mono modes.
- **Expressive input** — responds to velocity, pitch bend (±2 semitones), mod wheel, polyphonic and channel pressure, and sustain pedal with sample-accurate event timing.
- **Built-in arpeggiator** — host-tempo-synced arpeggiator with Up, Down, Up-Down, Random, and As Played patterns across musical rate divisions.

## Modular architecture

Patches are built from columns of audio modules that run top to bottom and are added together; cables feed one module's output into another's input, and any setting can be modulated:

- **Sources** — Oscillator (sine, triangle, saw, or square, with a phase-modulation input and up to 7-voice detuned unison) and colour-adjustable Noise.
- **Processors** — Multimode Filter (Low Pass, Band Pass, High Pass, Notch, Ladder LP), Formant filter, Ring Modulator, VCA, Drive (with wavefolder), Delay (with key-tracked comb/pluck mode), Bitcrusher, Math, and Pan.
- **Modulators** — ADSR Envelope, tempo-syncable LFO (sine, triangle, saw, square, random), and Random source, alongside velocity, note, gate, mod wheel, pitch bend, pressure, and the 8 macros.
- **Master effects** — 4 stereo effect slots after the voices with Stereo Delay (ping-pong and tempo sync), Chorus, Reverb, and Saturator.

## Controls & factory presets

Every patch exposes **Macro 1** through **Macro 8** (wired to patch-specific destinations), master **Level**, and a **Preset** selector covering 22 factory patches spanning leads, basses, plucks, bells, pads, drums, organs, and drones.

Not yet: a patch editor, user presets from Oscairn, and native sound contexts.

## Further reading

- [Parameters & presets](parameters.md) — full parameter table and the complete list of 22 factory presets.
- [Patch format & modules](patch.md) — XML patch layout, modulation sources, and reference tables for every module and effect.
- [Repository README](../README.md) — build instructions, upstream attribution, and AGPL-3.0-or-later license details.
