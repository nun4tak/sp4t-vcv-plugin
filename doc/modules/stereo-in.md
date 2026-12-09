# SP4T Stereo In

```{image} ../images/modules_exported/SP4T-Stereo-In.png
:alt: SP4T Stereo In
:class: module-panel
```

*Ambisonic encoder for one panned mono or stereo source.*

Places either a mono point source or a pair of L/R stereo point sources in 3D
space with the **AZ** (azimuth) and **ELEV** (elevation) knobs. The source is
mono when only the left input is patched, and stereo when both are. In the
latter case, **SPREAD** sets the angle between each of the two L/R sources and
the "mono" direction that the knobs point at.

With both inputs patched, AZ and ELEV point at that mono direction — the
midpoint of the pair — and not at either of the two sources, which straddle it
horizontally. Two things follow from that, worth knowing when elevating a
stereo source:

- The pair is always at one elevation: L and R are never one above the other.
- The wider SPREAD is, the less of ELEV the pair takes. Their elevation is
  `asin(cos(SPREAD) × sin(ELEV))`, so at the default spread of 45° an ELEV of
  90° places them at 45°, and at a spread of 90° they stay in the horizontal
  plane whatever ELEV says.

To put the two sources at different elevations, tilt the whole field with
[Rotate](rotate.md) after Stereo In, or place each source yourself with
[Source4 In](source4-in.md).

The switch next to the **AMB** output selects the order (1, 2, 3) of the encoded
ambisonic signal. Increasing the order encodes the sound field at a higher
spatial resolution, which results in more channels (4, 9, 16) carried by the
output polyphonic cable.

The switch below the **AZ** knob flips the sign of the azimuth angle for both
the knob and input CV: `+` follows the ambisonic convention (a
positive angle turns the source to the left) while `-` may be more intuitive
(turning the knob right moves the source to the right).

The screen shows the position(s) — direction(s) — of the source(s).
Different view modes are available via the right-click menu, which also sizes
the source labels: 60, 80, 100 or 120% of their standard size.

## Technical specifications

- **Width**: 10 HP
- **Inputs**:
  - L (mono), R
  - CVs: AZ and ELEV (bipolar), SPREAD (unipolar)
- **Outputs**:
  - AMB
- **Parameters**:
  - AZ (±180°), ELEV (±90°) and SPREAD (0–90°, default 45°) knobs, each with a
    trim
  - Azimuth sign switch
  - Ambisonic order switch (1, 2, 3)
- **Context menu**:
  - Display options: 3D view mode (`XY/Z projections` by default), source label
    size (100% by default)
