# SP4T Probe

```{image} ../images/modules_exported/SP4T-Probe.png
:alt: SP4T Probe
:class: module-panel
```

*Analyses how much energy of the sound field is concentrated around a given
direction.*

This module analyses the directivity of the input sound field **AMB** with
respect to a target direction given by **AZ** (azimuth) and **ELEV**
(elevation).

The analysis is similar to the one done in [Follow](follow.md), here taking
the target direction as a given constraint (input) rather than a free variable
(output).

```{admonition} Patch idea
:class: tip, dropdown

Connect [Follow](follow.md)'s **AZ** and **ELEV** CV outputs into PROBE's
corresponding CV inputs (knobs at their default position, attenuverters fully
clockwise, azimuth sign on `+`) to refine the analysis at the tracked DoA.
```

```{admonition} Module behavior with single vs. multi-source sound fields
:class: warning, dropdown

This module performs reliably when the input sound field is clearly dominated
by a single source (single plane wave), not always otherwise.

Please refer to the documentation of the [Follow](follow.md) module for details
on the analysis method and its caveats.
```

It computes two CV output values:

- **D/T** (Direct-to-Total energy ratio) represents how much energy of the sound
field is coming from one (any) direction rather than arriving from all around at
once.
- **ON AXIS** is proportional to the part of that energy which is coming from
the target direction.

```{admonition} Note on **D/T** and higher-order analysis
:class: note, dropdown

Regarding **D/T**, at *analysis order* > 1 both parts of the energy ratio are
biased towards the target direction. This is done on purpose to refine the
analysis there, like a probe steered towards that direction.

Note also that at higher analysis orders the **D/T** value here may differ
from the one in [Follow](follow.md), which is steering its analysis towards
the sphere sector with the greatest measured energy.
```

When the sound field is dominated by a single coherent source, **D/T** has a
high value (+10 V). If that source matches the target direction, **ON AXIS**
reaches a peak +10 V value as well, otherwise **ON AXIS** value decreases
gradually as the source moves away: +5 V at 60° off target, and 0 V at 90° and
beyond. Dialling up **Q** makes that fall-off steeper: the +5 V point moves
from 60° off target fully anticlockwise to 33° at twelve o'clock and 17° fully
clockwise.

```{admonition} Patch idea
:class: tip, dropdown

**ON AXIS** may be patched directly to a VCA, for example to expand or duck
an audio signal as the source gets closer to the target direction. Patched
into [Focus](focus.md)'s **LEVEL** input it does the same to that module's
beam, i.e. it opens the filter only while something is sounding at the target
direction. Coupled with a comparator module, the **ON AXIS** CV output may be
converted into a gate that stays open as long as the sound source stays close
to the target direction.
```

The module screen shows two dynamic arrows:

- grey-ish arrow: the directivity analysis results (arrow size is proportional
to **D/T**)
- purple arrow: the target direction (the size of the cap drawn around it
decreases as **Q** increases, and the cap is highlighted according to the **ON
AXIS** output value).

## Fine-tuning the analysis

The context menu of the module provides a few options to fine tune the analysis:

- **Analysis order**: at order 1, the analysis is done equally in all
  directions. At orders 2 and 3, the analysis is guided towards the target
  direction using max-rE weighting. By default, the order is set to **AUTO**
  (i.e., the order of the input ambisonic signal).
- **Analysis time**: the interval used to compute the time-averaged sound
  field energy and intensity vector (default: 20 ms). It sets the floor of
  the reaction time of the two CV outputs.
- **Analysis band**: can be used to filter out frequencies of the input sound
  field before performing the directivity analysis. This may be useful for
  isolating the dominant sound source to analyse.

## Technical specifications

- **Width**: 8 HP
- **Inputs**:
  - AMB
  - CVs: AZ and ELEV (bipolar), Q (unipolar)
- **Outputs**:
  - CVs: D/T and ON AXIS (unipolar)
- **Parameters**:
  - AZ (±180°, default 0°) and ELEV (±90°, default 0°) knobs, each with an
    attenuverter
  - Azimuth sign switch
  - Q (60° to 17°, default 60°) knob
- **Context menu**:
  - Analysis order (`auto` — the default, `1st`, `2nd`, `3rd`)
  - Analysis time (10 ms, 20 ms — the default, 50 ms, 100 ms)
  - Analysis band: high-pass, low-pass (both off by default)
