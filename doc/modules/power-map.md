# SP4T Power Map

```{image} ../images/modules_exported/SP4T-Power-Map.png
:alt: SP4T Power Map
:class: module-panel
```

*A sound field visualizer.*

This module shows, on a large screen, how much sound arrives from each direction
of the sphere, as a heat map. The input sound field **AMB** is passed through to
the **AMB** output unchanged.

```{admonition} A note on performance
:class: note, dropdown

The map is computed from a single broadband covariance matrix. There is no
latency, and very little work on the audio thread. The maps themselves are
computed on a separate thread (at up to 60 fps) and only while the screen
is on show.
```

## Views

**VIEW** picks the projection, either from the display (click it) or from the
context menu:

| View | |
|---|---|
| Hammer (the default) | the whole sphere in one equal-area oval, the front in the middle and the rear on the far sides. |
| Circles | three discs side by side: the side view seen from the right of the listener (front on the right), the top view seen from above (front up, left on the left) and the front view seen from behind the listener (left on the left). |
| Cartesian | azimuth across, from 180° on the left to −180° on the right with the front in the middle, and elevation from -90° to 90°. |

**Colour map** (context menu) is **Inferno** by default (same than matplotlib's
perceptually uniform map).

## Methods

**METHOD** picks how the map is computed. The first two are beamformers and
give true relative levels; the last two are subspace methods, whose peaks say
where sources are but not how loud they are:

| Method | |
|---|---|
| PWD (the default) | plane-wave decomposition: the power a beam steered in each direction picks up. The broadest of the four. |
| MVDR | minimum-variance distortionless response: a beam that nulls the rest of the field, sharper than PWD and still a power. |
| MUSIC | a subspace method: very sharp peaks at the source directions but possible "flickering" background. |
| Min-norm | a subspace method like MUSIC, with sharper peaks but possibly "ring-shaped". |

**Analysis order** (context menu) is **AUTO** by default, i.e. the order of the
input, which gives the sharpest map it allows. A lower setting gives the
blurrier map that order of input would have produced; a higher one is capped.

**Number of sources** (context menu) is how many sources MUSIC and Min-norm
assume, 1 to 8. It is greyed out with PWD and MVDR. Set to too few sources: one
of them vanishes from the map. Set to too many sources: spurious peaks appear in
the map.

```{admonition} Reading the map
:class: note

- The map shows directions, not distances.
- How sharp it can get depends on the order of the input. At 1st order every
  method is blurry.
- The values of the MUSIC and Min-norm have no particular meaning (use PWD or
  MVDR to compare levels).
- MVDR, MUSIC and Min-norm do not distinguish sources playing the same signal —
  a sound and its reflections, or one mono source panned to two places — and
  can put the peak between them.
```

## Levels on screen

**RANGE** sets the dynamic range on screen, from the top of the colour scale
down to its floor: 10 to 60 dB, 35 dB at twelve o'clock.

A beamformer map is wide where a subspace map is all peaks, so **RANGE** is the
control to reach for after changing **METHOD**: about 12 dB for PWD and MVDR,
36 to 48 dB for MUSIC and min-norm.

**Scale** (context menu) says what 0 dB at the top of the scale means:

- **Absolute** (the default): a fixed 5 V RMS, the full-scale audio level of
  the plugin's meters, so a quiet sound field shows as a quiet sound field and
  the map goes dark when the sound stops.
- **Relative**: the peak of the map itself, so a quiet field and a loud one
  with the same sources give exactly the same map.

MUSIC and Min-norm have no level in them at all, so they are read against their
own peak whichever is selected. The right end of the colour scale says which is
in force: **0 dB** on the absolute scale, **PEAK** otherwise.

A silent field leaves the map blank, and the screen says "NOT AMBISONIC" for a
cable with fewer than 4 channels.

## Averaging time and freeze

**TIME** is how fast the map react to the real-time sound signal: 5 ms to 2 s on
a logarithmic scale, 100 ms at twelve o'clock.

**FREEZE** holds the map on screen, and is saved with the patch. The switch
beside its CV input sets what the button and the input do: toggle the freeze
(**LATCH**) or hold it while pressed (**MOM**). The analysis carries on in the
background while frozen, so unfreezing shows the current sound field at once.

## Analysis band

**High-pass** (off, 100, 200 or 500 Hz) and **low-pass** (off, 2, 4 or 8 kHz),
both in the context menu, restrict the analysis to a frequency range — to keep
rumble out of the map, for instance. They change nothing of the **AMB**
output.

## Channel LEDs

The sixteen LEDs under the right end of the screen show the level of each ACN
channel of the input, one column per order. How many columns light up is the
order of the signal on the cable: four LEDs for 1st order, nine for 2nd, all
sixteen for 3rd.

## Technical specifications

- **Width**: 18 HP
- **Inputs**:
  - AMB
  - CV: FREEZE (gate or trigger)
- **Outputs**:
  - AMB, the input passed through unchanged
- **Parameters**:
  - RANGE (10 to 60 dB, default 35 dB) and TIME (5 ms to 2 s logarithmic,
    default 100 ms) knobs, both centred on their default
  - VIEW (cartesian, Hammer, circles) and METHOD (PWD, MVDR,
    MUSIC, min-norm) displays (dropdowns)
  - FREEZE button, with a MOM / LATCH switch
- **LEDs**:
  - 16, one per ambisonic channel of the input
- **Context menu**:
  - Display options: scale (`absolute`, 0 dB = 5 V RMS — the default,
    `relative to the peak of the map`), colour map (`Inferno` — the default,
    `Ayu`), show map labels (on by default)
  - View (`cartesian`, `Hammer` — the default, `circles`)
  - Method (`PWD` — the default, `MVDR`, `MUSIC`, `min-norm`)
  - Analysis order (`auto` — the default, `1st`, `2nd`, `3rd`)
  - Number of sources (MUSIC / min-norm) (1 to 8, 1 by default)
  - Analysis band: high-pass (off — the default, 100 Hz, 200 Hz,
    500 Hz), low-pass (off — the default, 2 kHz, 4 kHz, 8 kHz)
