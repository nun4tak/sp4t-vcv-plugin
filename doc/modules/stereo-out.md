# SP4T Stereo Out

```{image} ../images/modules_exported/SP4T-Stereo-Out.png
:alt: SP4T Stereo Out
:class: module-panel
```

*Decodes the sound field to a pair of stereo speakers.*

This module decodes the input sound field **AMB** to two virtual speakers
placed in front of the listener, in the horizontal plane, and carried by the
**L** and **R** outputs. **SPREAD** is the angle between each speaker and the
X (front-rear) axis: 0° makes both outputs the same (mono), 90° is hard
left/right. It has a trim (attenuverter) and a CV input.

The pair is symmetric about the front axis and there is no orientation
control. To aim it, turn the whole field with [Rotate](rotate.md) before this
module.

This is the cheapest decoder of the plugin on CPU, and the most basic: a pair of
speakers in the horizontal plane carries little of a 3D field (for some
applications this may be the desired effect). For headphones, see [Ears
Out](ears-out.md); for a pair of coincident virtual microphones, [XY-MS
Out](xy-ms-out.md); for the whole horizontal field on two channels, [UHJ
Out](uhj-out.md).

## Decoding order

**Decoding order** (context menu) says how much of the input the two virtual
speakers are fed from:

- **Auto**: the order of the input ambisonic signal (see below).
- **1st** (the default): only the four 1st-order ambisonic channels, i.e., what
  a pair of speakers can really carry, which is how [Channels
  Out](channels-out.md) treats a two-speaker layout.
- **1st (Mid/Side)** (earlier named "crude mode"): cheaper still and less
  accurate, reading the W and Y ambisonic channels alone.

On **Auto** a higher-order input is decoded at its native order instead of being
clamped to what a pair of speakers can carry. Each virtual speaker is then fed
from a narrower beam as the order rises, and the panning sharpens with it. That
yields more separation than two speakers can really render. The **Auto** mode is
therefore a sound-design effect rather than a realistic rendering of a sound
field.

## Max-rE weighting

**Max-rE weighting** (context menu, on by default) is a gain applied per
ambisonic order. It widens the beam feeding each virtual speaker and lowers its
side lobes, i.e., it slightly reduces spatial precision for maintaining spatial
accuracy.

## Output level

**Diffuse-field level compensation** (context menu, on by default) keeps the
overall level of the output the same for a sound field encoded at different
ambisonic orders. Left off, a 3rd-order field comes out 5.6 dB quieter than the
same field encoded at 1st order, the beams gathering less of it as they narrow.
When it is on, a source in the direction of either speaker gets louder as the
order rises instead.

## Technical specifications

- **Width**: 4 HP
- **Inputs**:
  - AMB
  - CV: SPREAD (unipolar)
- **Outputs**:
  - L, R
- **Parameters**:
  - SPREAD (0–90°, default 45°) knob, with an attenuverter for its CV input
- **Context menu**:
  - Decoding order (`auto`, `1st` — the default, `1st (Mid/Side)`)
  - Max-rE weighting (on by default, not in Mid/Side)
  - Diffuse-field level compensation (on by default, not in Mid/Side)
