# SP4T Beams Out

```{image} ../images/modules_exported/SP4T-Beams-Out.png
:alt: SP4T Beams Out
:class: module-panel
```

*Decodes the sound field with up to 16 virtual microphones pointed in
arbitrary directions.*

A multi-beam decoder: each output is one virtual microphone (a *beam*) placed
at the centre of the scene and pointed where you tell it, i.e. what such a
microphone would pick up. Each beam has its own jack, numbered 1 to 16, and
all of them are on the **POLY** output as well, in the same order — that one
carries as many channels as the highest beam in use.

This is the same idea as SPARTA's Beamformer and is built on the same
[Spatial Audio Framework](https://github.com/leomccormack/Spatial_Audio_Framework)
beam weights, with at most 16 beams and no latency: the beams are applied
sample by sample in the time domain.

The beam directions are typed in, not modulated: there is no CV over them. To
steer the beams, turn the whole field with [Rotate](rotate.md) before this
module. For a coincident stereo pair with a continuously variable first-order
pattern, see [XY-MS Out](xy-ms-out.md); to decode onto a speaker layout,
see [Channels Out](channels-out.md), whose SAD method is itself a beam per
channel.

**LAYOUT** names the beam layout and the buttons on either side step through
the presets; clicking the name opens the list, which is also in the right-click
menu. Editing anything afterwards shows "Custom". The presets are the
geometries of Ambisonic microphone arrays, each one in the same directions and
the same order as the [Channels Out](channels-out.md) preset of the same
solid, so a beam layout and a speaker layout of one solid match channel by
channel. Arrays of more than 16 capsules are left out.

| Preset | Beams | |
|---|---|---|
| Tetrahedral (the default) | 4 | the capsules of a tetrahedral (A-format) microphone, in the usual A-format order: front-left-up, front-right-down, back-left-down, back-right-up |
| Octahedral | 6 | front, left, back, right, up, down |
| Cubic | 8 | the corners of a cube, the top face first |
| Icosahedral | 12 | up, a ring of five at 26.6°, a ring of five at −26.6°, down |

The table below holds the 16 beams, four at a time; **PAGE** turns to the next
four and the LEDs between the buttons show where you are. **AZ** and **ELEV**
are the direction the beam looks in, in degrees — azimuth positive to the left,
elevation positive upwards. Type a value and press Enter. Setting one of the
two on an unused beam sets the other to zero, so that a row is never half
filled in; emptying a field, or "Clear beam" in the row's right-click menu,
gives the beam up, and it then shows `---` and stays silent even when beams
above it are in use. Tab and Shift-Tab walk along the fields, turning the page
at either end; out-of-range values are clamped and anything unparsable goes
back to what it was.

All the beams share one **PATTERN** and one **ORDER**. The order sets how
sharp they are, roughly 30 to 40% narrower per order; the pattern decides how
that width is traded against what comes in from the sides and the rear:

| Pattern | Width | Side and rear lobes |
|---|---|---|
| Cardioid (the default) | the widest | a null straight behind and no inverted lobe |
| Hypercardioid | the sharpest | the largest, some of them of inverted polarity |
| Max-rE | in between | much smaller than the hypercardioid's |

At order 1 these are the classic first-order microphone patterns — cardioid,
hypercardioid, and close to a supercardioid for max-rE — so the module can
render the virtual capsules of a real Ambisonic microphone: the Tetrahedral
preset at **ORDER** 1 with a cardioid pattern gives the four capsules of a
tetrahedral microphone, i.e. an A-format signal.

**ORDER** is **AUTO** by default, which takes the order of the input, i.e. the
sharpest beams it allows, at full level. Setting it to 1, 2 or 3 below the
order of the input gives exactly the beams of that order, deliberately wider,
the higher input channels going unused. The beams can't be sharper than the
input signal allows: set above the order of the input, they come out quieter
and their shape changes slightly, with more sound picked up from behind.

| Level in the look direction | 2nd order on a 1st-order input | 3rd on 1st | 3rd on 2nd |
|---|---|---|---|
| Cardioid | −1.6 dB | −3.1 dB | −0.4 dB |
| Hypercardioid | −7.0 dB | −12.0 dB | −5.0 dB |
| Max-rE | −4.1 dB | −7.8 dB | −2.4 dB |

The screen above shows where the beams point, each labelled with its number,
and says "NO BEAM" while none is in use. The view modes and the label size
of the right-click menu are the same as on the encoders, and **Show current
page only** narrows the screen to the page the table is on, as it does on
[Channels Out](channels-out.md).

The beam itself is drawn on a small card in the bottom left corner of that
screen: the horizontal cross-section of the pattern, seen from above and
pointing up (front) whatever the view, on a dB scale running from 0 dB at the
outer edge down to −30 dB at the pivot. A linear scale would make the higher
orders of the three patterns look alike; what tells them apart is the side and
rear lobes, which are tiny in linear. Lobes of inverted polarity are drawn as
a dim plain line.

What the card shows is the beam **ORDER** and **PATTERN** ask for — with
**AUTO**, the beam of the order of the incoming signal — and not what an
**ORDER** above the order of the input actually comes out as, which is the
table above. The card covers a good part of the directions, so it is only up
when it has something to say: it appears whenever the pattern or the order of
the beams changes and fades out after a couple of seconds, leaving the view
clear the rest of the time.

Hypercardioid and max-rE beams have side and rear lobes of inverted polarity:
a sound sitting in one of those comes out with its polarity flipped. The beams
also have ideal, frequency-independent patterns. With a recording from a real
microphone array they are less accurate at low frequencies, where the higher
orders of the recording are weaker, and above the spatial aliasing frequency of
the array.

Levels follow the usual convention: a source at 5 V in the direction of a beam
comes out at 5 V on that beam, whatever the order and the pattern.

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
