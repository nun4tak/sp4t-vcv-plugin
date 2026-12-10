# SP4T Stereo In

```{image} ../images/modules_exported/SP4T-Stereo-In.png
:alt: SP4T Stereo In
:class: module-panel
```

*Encodes one panned mono or stereo point source.*

Point either a mono source or a pair of L/R stereo sources in a direction given
by **AZ** (azimuth) and **ELEV** (elevation). The source is mono when only the
left input is patched, and stereo when both are. In the latter case, **SPREAD**
sets the 0–90° angle between each of the two L/R sources and the "mono"
(midpoint) direction.

Those three angles each have their knob, trim and CV input on the panel: a
bipolar CV through an attenuverter for **AZ** and **ELEV**, a unipolar one
through an attenuator for **SPREAD**. **AZ** and **ELEV** have finite ranges of
±180° and ±90° respectively, although spinning the sources is still possible
with [Spin](spin.md) or by patching a ramp LFO to their CV input.

**AMB** is the output encoded ambisonic signal. The switch next to it selects
its order (1, 2, 3). Increasing the order encodes the sound field at a higher
spatial resolution, which results in more channels (4, 9, 16) carried by the
output polyphonic cable.

The screen on the panel shows the direction(s) of the input source(s). Different
view modes (projections) are available via the context menu.

## Stereo source and its elevation

When a stereo source is patched, both **AZ** and **ELEV** point at the "mono"
(midpoint) direction, and the directions of the L and R sources are each at
**SPREAD** degrees from it, on opposite sides. This affects the elevation that
the stereo pair actually reaches.

The wider **SPREAD** is, the lower the elevation that the stereo sources can
reach, even when **ELEV** is set higher. At the default spread of 45° their
elevation does not exceed 45°, and at a spread of 90° they remain in the
horizontal plane for any **ELEV**.

Both L and R are at the same elevation given by

`z = asin(cos(SPREAD) × sin(ELEV))`

To put the two sources at different elevations, tilt the whole field with
[Rotate](rotate.md) after Stereo In, or place each source with
[Source4 In](source4-in.md).

## Azimuth sign (Ambisonics conventions)

By default, the sign of the azimuth angle is positive and follows the ambisonic
convention, i.e., a positive angle turns the source to the left. The sign can be
flipped for both the knob and CV input with the switch below the **AZ** knob for
a more intuitive behaviour (turning the knob right moves the source to the
right).

## Technical specifications

- **Width**: 10 HP
- **Inputs**:
  - L (mono), R
  - CVs: AZ and ELEV (bipolar), SPREAD (unipolar)
- **Outputs**:
  - AMB
- **Parameters**:
  - AZ (±180°), ELEV (±90°) and SPREAD (0–90°, default 45°) knobs, each with an
    attenuverter for its CV input (an attenuator for SPREAD)
  - Azimuth sign switch
  - Ambisonic order switch (1, 2, 3)
- **Context menu**:
  - Display options: 3D view mode (`XY/Z projections` by default), source label
    size (100% by default)
