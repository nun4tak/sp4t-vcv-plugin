# SP4T Focus

```{image} ../images/modules_exported/SP4T-Focus.png
:alt: SP4T Focus
:class: module-panel
```

*Keeps or removes the sound that arrives from one direction.*

A spatial filter. One beam — a virtual microphone, as on
[Beams Out](beams-out.md) — is pointed at the direction set by **AZ** and
**ELEV**, and the switch says what to do with what it picks up:

- **KEEP**: only the sound from that direction comes out. A spatial
  band-pass.
- **CUT**: that sound is taken out and everything else stays. A spatial
  band-reject.

**ORDER** and **PATTERN** set how wide the beam is, which is the **Q** of this
filter: the same two settings as on [Beams Out](beams-out.md), with the
same displays and the same card drawn over the screen. The beam also leaves on
the **BEAM** jack as plain audio, and the filtered field on **AMB**.

What the module computes, with `b` the beam, `u` the target direction and `w`
the **DRY/WET** setting:

    BEAM = b x LEVEL / 10 V
    F    = BEAM re-encoded at u
    AMB  = (1 - w) x in + w x F   (KEEP)
    AMB  = in - w x F             (CUT)

In **KEEP** the output is the beam put back where it came from, so off-target
sound is gone and what is kept collapses to a point: a spotlight rather than a
scene. **DRY/WET** mixes it back with the original field.

In **CUT** the beam is subtracted instead. A plane wave from the target then
cancels exactly — at any order, with any pattern, broadband, with no delay and
no comb filtering — because a beam has unity gain in the direction it looks
in, so what is subtracted is exactly what came in. **DRY/WET** becomes the
depth of the cut: fully wet removes the source, halfway brings it down by
about 6 dB.

Two things follow from the beam being the filter:

- **The hole in CUT is as wide as the beam.** A source 30° off target has a
  scaled copy of itself subtracted at the target direction, so it loses level
  and its image pulls towards the target. A spatial notch is a beam the way a
  frequency notch is an allpass minus a band-pass. **CUT** therefore wants the
  highest order the input carries; at 1st order it removes most of the scene.
- **Hypercardioid and max-rE beams have side and rear lobes of inverted
  polarity.** In **KEEP**, a sound sitting in one of those comes out inverted
  at the target direction; in **CUT** it is *added* at the target rather than
  removed. Cardioid has no inverted lobe.

**ORDER** cannot make the beam sharper than the input allows: set above the
order of the input it is capped there. This is the one difference from
[Beams Out](beams-out.md), which lets a beam above the input order come out
quieter — here that would leave the target only partly cancelled in **CUT**.
The display keeps showing what was asked for, and the card over the screen
draws the beam actually applied.

**LEVEL** is a VCA on the beam, 0 V to 10 V for a gain of 0 to 1, normalled to
10 V so that the beam passes untouched with nothing patched. It is the way to
gate the filter: [Probe](probe.md)'s **ON AXIS** output patched in opens it
only while something is actually sounding at the target direction, which in
**CUT** means the neighbouring sound is damaged only in the moments the cut
buys something. There is no smoothing of its own — Probe's outputs are already
slew-limited, and a stepped CV steps the beam, as it would through any VCA.

**AZ** and **ELEV** work as on [Stereo In](stereo-in.md) and
[Probe](probe.md): the knob plus the CV through its attenuverter, 5 V
spanning 180° of azimuth or 90° of elevation. That is the scale of
[Follow](follow.md)'s **AZ** and **ELEV** outputs, so Follow patches
straight in with the attenuverters at 100% — the filter then tracks whatever
Follow is hearing. The attenuverters start at zero, so a CV does nothing until
they are turned up. The right-click menu has the azimuth direction
(positive to the left by default, the ambisonic convention Follow outputs).

In **CUT** the **BEAM** output carries what was taken out while **AMB** carries
everything else, which makes the module a spatial splitter: pull a source out
of a field, process it on its own, and encode it back somewhere else.

The screen shows the target direction, marked **B** in the green of the beam,
circled while the switch is on **CUT** to say that this is the direction being
taken out. It follows the knobs and the CVs, so a modulated target can be
watched moving. The view modes and the label size of the right-click
menu are the same as on the encoders.

Throwing the **KEEP** / **CUT** switch crossfades between the two over 5 ms
rather than jumping, so it does not click: fully wet, with a source on target,
the two modes are a whole signal apart.

Levels follow the usual convention: a source at 5 V in the target direction
comes out at 5 V on **BEAM**.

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
