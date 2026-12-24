# The patch

A patch is XML, saved in the plugin's state after its parameter values. Its format is chillbeast's; the comment at the top
of [mt_modular_patch.h](../upstream/modular/mt_modular_patch.h) is the reference. `docs-tests` compares the lists below with
the engine.

```xml
<MODULAR_PATCH name="Init" voices="8" playMode="0" glide="0" macroName1="Brightness">
  <MODULE id="1" type="osc" col="0" row="0" wave="2" level="0.5"/>
  <MODULE id="3" type="vca" col="0" row="1" gain="0">
    <MOD param="gain" source="module:2" depth="1"/>
  </MODULE>
  <MODULE id="2" type="adsr" col="1" row="1" attack="0.005"/>
  <FX id="5" type="reverb" slot="0" mix="0.3"/>
</MODULAR_PATCH>
```

- `voices`: up to 16, 8 by default. `playMode`: 0 poly, 1 mono, 2 legato. `glide`: 0 to 2 seconds, in the mono modes.
- At most 48 modules and 4 effects play, what an editor's grid of 8 columns and 6 rows and its 4 slots hold; further ones in
  the file are left out.
- `macroName1` to `macroName8`: the macros' names in an editor. The plugin's parameters keep the names Macro 1 to 8.
- `arp`, `arpRate`, `arpOctaves` and `arpGate`: the arpeggiator (below), which follows the host's tempo, not its position.
- A `MODULE`'s audio runs down its column (`col`) in `row` order, and the columns are added together.
- A `CABLE` inside a module (`source`, `amount` from -1 to 1) adds another module's output to its input.
- A `MOD` inside a module or effect adds `depth` (-1 to 1, a share of the setting's travel) times a source to the setting `param`.
- An `FX` is a stereo effect after the voices, in one of 4 slots. It takes only sources that are not per voice.

## Arpeggiator

<!-- generated:arpeggiator -->
Patterns (`arp`, from 0): Off, Up, Down, Up-Down, Random, As Played.
Rates (`arpRate`, from 0): 1/4, 1/8, 1/16, 1/32, 1/8 T, 1/16 T.
<!-- /generated:arpeggiator -->

## Modulation sources

A modulator module is a source too, as `module:` and its `id`.

<!-- generated:sources -->
- `velocity`, per voice
- `note`, per voice
- `gate`, per voice
- `modwheel`
- `bend`
- `pressure`, per voice
- `macro1`
- `macro2`
- `macro3`
- `macro4`
- `macro5`
- `macro6`
- `macro7`
- `macro8`
<!-- /generated:sources -->

## Modules

<!-- generated:modules -->
### Oscillator (`osc`, source)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `wave` | Wave |  | 0 to 3, whole numbers | 2 | Sine, Triangle, Saw, Square |
| `tune` | Tune | st | -48 to 48 | 0 |  |
| `fine` | Fine | ct | -100 to 100 | 0 |  |
| `pw` | Pulse Width |  | 0.05 to 0.95 | 0.5 |  |
| `level` | Level |  | 0 to 1 | 0.5 |  |
| `input` | Input |  | 0 to 2, whole numbers | 0 | Add, Phase Mod, Replace |
| `pm` | PM Depth |  | 0 to 4 | 1 |  |
| `unison` | Unison |  | 1 to 7, whole numbers | 1 |  |
| `spread` | Spread | ct | 0 to 100 | 20 |  |

### Noise (`noise`, source)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `color` | Colour |  | 0 to 1 | 0 |  |
| `level` | Level |  | 0 to 1 | 0.5 |  |

### Filter (`filter`, processor)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `mode` | Mode |  | 0 to 4, whole numbers | 0 | Low Pass, Band Pass, High Pass, Notch, Ladder LP |
| `cutoff` | Cutoff | Hz | 20 to 20000, logarithmic | 2000 |  |
| `reso` | Resonance |  | 0 to 1 | 0.2 |  |
| `track` | Key Track |  | 0 to 1 | 0 |  |

### Formant (`formant`, processor)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `vowel` | Vowel |  | 0 to 4 | 0 |  |
| `shift` | Shift | st | -12 to 12 | 0 |  |
| `reso` | Resonance |  | 0 to 1 | 0.5 |  |
| `mix` | Mix |  | 0 to 1 | 1 |  |

### Ring Mod (`ring`, processor)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `track` | Key Track |  | 0 to 1, whole numbers | 1 | Off, On |
| `tune` | Tune | st | -24 to 48 | 7 |  |
| `freq` | Freq | Hz | 20 to 5000, logarithmic | 440 |  |
| `mix` | Mix |  | 0 to 1 | 1 |  |

### VCA (`vca`, processor)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `gain` | Gain |  | 0 to 1 | 1 |  |

### Envelope (`adsr`, modulator)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `attack` | Attack | s | 0.001 to 10, logarithmic | 0.005 |  |
| `decay` | Decay | s | 0.001 to 10, logarithmic | 0.3 |  |
| `sustain` | Sustain |  | 0 to 1 | 0.7 |  |
| `release` | Release | s | 0.001 to 10, logarithmic | 0.3 |  |
| `velocity` | Velocity |  | 0 to 1 | 0.5 |  |

### LFO (`lfo`, modulator)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `shape` | Shape |  | 0 to 4, whole numbers | 0 | Sine, Triangle, Saw, Square, Random |
| `rate` | Rate | Hz | 0.02 to 40, logarithmic | 2 |  |
| `retrig` | Retrigger |  | 0 to 1, whole numbers | 1 | Off, On |
| `polarity` | Polarity |  | 0 to 1, whole numbers | 0 | Bipolar, Unipolar |
| `amount` | Amount |  | 0 to 1 | 1 |  |
| `sync` | Sync |  | 0 to 13, whole numbers | 0 | Free, 4 Bars, 2 Bars, 1 Bar, 1/2, 1/4, 1/8, 1/16, 1/32, 1/4 T, 1/8 T, 1/16 T, 1/4 D, 1/8 D |

### Random (`random`, modulator)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `polarity` | Polarity |  | 0 to 1, whole numbers | 0 | Bipolar, Unipolar |

### Math (`math`, processor)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `gain` | Gain |  | -4 to 4 | 1 |  |
| `offset` | Offset |  | -1 to 1 | 0 |  |
| `shape` | Shape |  | 0 to 2, whole numbers | 0 | Linear, Rectify, Clip |

### Drive (`drive`, processor)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `drive` | Drive |  | 0 to 1 | 0.3 |  |
| `fold` | Fold |  | 0 to 1 | 0 |  |
| `bias` | Bias |  | -1 to 1 | 0 |  |
| `level` | Level |  | 0 to 1 | 0.7 |  |

### Delay (`delay`, processor)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `time` | Time | ms | 0.1 to 1000, logarithmic | 250 |  |
| `track` | Key Track |  | 0 to 1, whole numbers | 0 | Off, On |
| `tune` | Tune | st | -24 to 24 | 0 |  |
| `feedback` | Feedback |  | -0.99 to 0.99 | 0.5 |  |
| `damp` | Damping |  | 0 to 1 | 0.2 |  |
| `mix` | Mix |  | 0 to 1 | 0.5 |  |

### Crusher (`crush`, processor)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `bits` | Bits |  | 1 to 16, whole numbers | 8 |  |
| `rate` | Downsample |  | 1 to 32, whole numbers | 1 |  |
| `mix` | Mix |  | 0 to 1 | 1 |  |

### Pan (`pan`, processor)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `pan` | Pan |  | -1 to 1 | 0 |  |

<!-- /generated:modules -->

## Effects

<!-- generated:effects -->
### Stereo Delay (`fxdelay`, effect)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `time` | Time | ms | 10 to 2000, logarithmic | 375 |  |
| `feedback` | Feedback |  | 0 to 0.95 | 0.4 |  |
| `pingpong` | Ping-Pong |  | 0 to 1, whole numbers | 1 | Off, On |
| `damp` | Damping |  | 0 to 1 | 0.3 |  |
| `mix` | Mix |  | 0 to 1 | 0.3 |  |
| `sync` | Sync |  | 0 to 13, whole numbers | 0 | Free, 4 Bars, 2 Bars, 1 Bar, 1/2, 1/4, 1/8, 1/16, 1/32, 1/4 T, 1/8 T, 1/16 T, 1/4 D, 1/8 D |

### Chorus (`chorus`, effect)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `rate` | Rate | Hz | 0.05 to 5, logarithmic | 0.4 |  |
| `depth` | Depth |  | 0 to 1 | 0.5 |  |
| `mix` | Mix |  | 0 to 1 | 0.5 |  |

### Reverb (`reverb`, effect)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `size` | Size |  | 0 to 1 | 0.6 |  |
| `damp` | Damping |  | 0 to 1 | 0.4 |  |
| `width` | Width |  | 0 to 1 | 1 |  |
| `mix` | Mix |  | 0 to 1 | 0.25 |  |

### Saturator (`fxdrive`, effect)

| Setting | Name | Unit | Range | Default | Choices |
| --- | --- | --- | --- | --- | --- |
| `drive` | Drive |  | 0 to 1 | 0.3 |  |
| `tone` | Tone | Hz | 200 to 20000, logarithmic | 8000 |  |
| `level` | Level |  | 0 to 1 | 0.8 |  |

<!-- /generated:effects -->
