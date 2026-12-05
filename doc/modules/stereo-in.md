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

- **Width**: 10 HP
- **In**: L (mono), R — **Out**: AMB
- **Knobs**: AZ (±180°), ELEV (±90°), SPREAD (0–90°, default 45°), each with a
  CV input and a trim

