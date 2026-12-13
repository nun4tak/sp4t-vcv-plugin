# SP4T Beams Out

```{image} ../images/modules_exported/SP4T-Beams-Out.png
:alt: SP4T Beams Out
:class: module-panel
```

*Decodes the sound field to a layout of up to 16 virtual microphones.*

This module decodes the input sound field **AMB** into a set of virtual
microphones or beams, each one placed at the centre of the sound field and
pointed in a direction given by **AZ** (azimuth) and **ELEV** (elevation)
angles, distributed following a given **LAYOUT** (one direction per beam),
either predefined or custom. Each output beam carries what such a microphone
would pick up.

Each of the 16 beams has its own output jack, numbered 1 to 16. The **POLY**
output carries all of them on one polyphonic cable, in the same order, with as
many channels as the highest beam in use.

The beam directions are typed in via the table on the panel and are not meant
to be modulated here (no CV input). For moving beams, turn the whole field with
[Rotate](rotate.md) before this module. For a coincident stereo pair with a
continuously variable first-order pattern, see [XY-MS Out](xy-ms-out.md); to
decode onto a speaker layout, see [Channels Out](channels-out.md), whose SAD
method is itself one beam per channel.

The screen on the panel shows the directions of the beams, labelled by beam
number. Different view modes (projections) are available via the context menu,
where it is also possible to configure which beams are displayed (all beams or
only the ones of the current page).

## Beam layouts

### Pre-defined layouts

The pre-defined layouts are common geometries used by Ambisonic microphone
arrays. For a 1st-order ambisonic input signal, this module may therefore mimic
the raw microphone signals of such microphones (A-format), although real
microphone arrays do not have perfectly coincident capsules (unlike the virtual
beams here) and require correction before encoding their raw signals to
Ambisonics (B-format).

| Preset | Beams | |
|---|---|---|
| Tetrahedral (the default) | 4 | the capsules of a tetrahedral (A-format) microphone, in the usual A-format order: front-left-up, front-right-down, back-left-down, back-right-up |
| Octahedral | 6 | front, left, back, right, up, down |
| Cubic | 8 | the corners of a cube, the top face first |
| Icosahedral | 12 | up, a ring of five at 26.6°, a ring of five at −26.6°, down |

### Custom layouts

The table on the module panel shows the directions of the 16 beams, four at a
time, and is edited in the same way as the one on
[Channels Out](channels-out.md), minus the LFE column. A beam left without a
direction shows `---` and stays silent.

## Beam order and pattern

All the beams share one **ORDER** and one **PATTERN** (drawn on the module
screen when changed). The order sets how sharp the beams are, roughly 30 to 40%
narrower per order, and the pattern is one of the three below:

| Pattern | Width | Side and rear lobes |
|---|---|---|
| Cardioid (the default) | the widest | a null straight behind and no inverted lobe |
| Hypercardioid | the sharpest | the largest, some of them of inverted polarity |
| Max-rE | in between | much smaller than the hypercardioid's |

At order 1 these are the classic first-order microphone patterns: cardioid,
hypercardioid, and close to a supercardioid for max-rE.

Hypercardioid and max-rE beams have side and rear lobes of inverted polarity:
a sound arriving in one of those lobes comes out with its polarity flipped.

```{admonition} Ideal beam patterns
:class: note, dropdown

The beams have ideal patterns, the same at every frequency. A real microphone
array cannot deliver that: its higher orders fade out at low frequencies, and
its directional information breaks down above its spatial aliasing frequency.
```

**ORDER** is **AUTO** by default, i.e., the order of the input signal, which
gives the sharpest beams that the signal allows. Set to 1, 2 or 3 below the
order of the input, it gives exactly the beams of that order, deliberately
wider, and the higher-order input ambisonic channels are not used. Set above
the order of the input, the beams cannot get any sharper and come out quieter.

## Technical specifications

- **Width**: 14 HP
- **Inputs**:
  - AMB
- **Outputs**:
  - 1 to 16, one per beam
  - POLY, every beam on one polyphonic cable
- **Parameters**:
  - LAYOUT, ORDER (AUTO, 1, 2, 3) and PATTERN (cardioid,
    hypercardioid, max-rE) displays (dropdowns)
  - Table with BEAM, AZ, ELEV columns, one row per beam (4 pages of 4 rows)
- **Context menu**:
  - Display options: show current page only (off by default), 3D view mode
    (`XY/Z projections` by default), source label size (100% by default)
  - Layout (`tetrahedral` by default)
  - Beam order (`auto` — the default, `1st`, `2nd`, `3rd`)
  - Beam pattern (`cardioid` — the default, `hypercardioid`, `max-rE`)
