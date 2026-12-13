# SP4T Focus

```{image} ../images/modules_exported/SP4T-Focus.png
:alt: SP4T Focus
:class: module-panel
```

*Keeps or removes the sound that arrives from one direction.*

This module is a spatial filter applied on the **AMB** input signal. One beam —
a virtual microphone, as on [Beams Out](beams-out.md) — is pointed at a *target
direction* given by **AZ** (azimuth) and **ELEV** (elevation), and the switch in
the middle of the panel determines how the signal captured by the beam is
handled: **KEEP** passes only the sound from that direction (spatial band-pass)
while **CUT** takes that sound out and leaves everything else (spatial
band-reject).

As shown in {numref}`fig:focus-path`, an internal VCA allows to modulate the
level of the beam signal with the **LEVEL** unipolar CV input (normalled to 10 V
so that the beam passes untouched with nothing patched). The beam itself then
leaves as plain audio on **BEAM**, while the filtered sound field is further
mixed with the input field according to **DRY/WET** before it leaves on the
**AMB** output. Full wet in **KEEP** mode only passes the beam filtered signal
through the **AMB** output, while in **CUT** mode it removes it completely.

The screen on the panel shows the target direction (circled symbol while the
switch is on **CUT**).

```{figure} ../images/focus_signal_path.svg
:scale: 100 %
:name: fig:focus-path
:alt: signal path of the Focus module
:class: custom-figure-spacing

Signal path of Focus.
```

```{admonition} Patch ideas
:class: tip, dropdown

- **Split a source out of the field.** In **CUT**, **BEAM** carries what was
  taken out and **AMB** everything else: process **BEAM** with any mono effect
  and encode it back where you like with [Stereo In](stereo-in.md) or
  [Source4 In](source4-in.md).
- **Follow a moving source.** Patch [Follow](follow.md)'s **AZ** and **ELEV**
  outputs into the Focus CV inputs of the same names and turn both
  attenuverters to 100%: the scales match (5 V for 180° of azimuth, 90° of
  elevation), so the beam tracks whatever Follow is hearing.
- **Duck one field by a source in another.** Aim [Probe](probe.md) at a voice
  in one sound field *A* and patch its **ON AXIS** output into the **LEVEL** of
  a Focus set to **CUT** on an ambient field *B*, aimed at the same direction.
  Sum field *A* with the filtered field *B*, i.e., the **AMB** output of Focus,
  in [Mix3](mix3.md): the ambient loses only what comes from the voice's
  direction, and only while the voice sounds. Patch field *A* into
  [Follow](follow.md) and drive both directions from it, so the ducking tracks
  the voice as it moves.
```

## Beam order and pattern

**ORDER** and **PATTERN** set how wide the beam is (as on [Beams
Out](beams-out.md), although here **ORDER** cannot make the beam sharper than
the input **AMB** allows).

```{admonition} Things to watch out regarding the beam **ORDER** and **PATTERN**
:class: warning

- In **CUT** mode a low-order (wide) beam would remove a large part of
  the sound field.

- Hypercardioid and max-rE beams have side and rear lobes of inverted polarity!
  In **KEEP** mode, a sound sitting in one of those lobes comes out inverted at
  the target direction; in **CUT** mode it is *added* at the target rather than
  removed. A cardioid beam has no inverted lobe.
```

## Technical specifications

- **Width**: 10 HP
- **Inputs**:
  - AMB
  - CVs: AZ and ELEV (bipolar), DRY/WET (unipolar), LEVEL (unipolar, a VCA
    on the beam: 0 to +10 V for a gain of 0 to 1, normalled to +10 V)
- **Outputs**:
  - BEAM (audio)
  - AMB
- **Parameters**:
  - AZ (±180°, default 0°), ELEV (±90°, default 0°) and DRY/WET (0 to 100%,
    default 100%) knobs, each with an attenuverter
  - KEEP / CUT switch
  - ORDER (AUTO, 1, 2, 3) and PATTERN (cardioid, hypercardioid,
    max-rE) displays (dropdowns)
- **Context menu**:
  - Display options: 3D view mode (`XY/Z projections` by default), source label
    size (100% by default)
  - Azimuth direction (`positive = left`, the ambisonic convention — the
    default, `positive = right`)
  - Beam order (`auto` — the default, `1st`, `2nd`, `3rd`)
  - Beam pattern (`cardioid` — the default, `hypercardioid`, `max-rE`)
