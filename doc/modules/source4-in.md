# SP4T Source4 In

```{image} ../images/modules_exported/SP4T-Source4-In.png
:alt: SP4T Source4 In
:class: module-panel
```

*Encodes up to four moving point sources, or 64 with polyphonic cables.*

This module can encode four directional source inputs, one per column on the
panel, each with its own **AZ** and **ELEV** knobs and bipolar CV inputs. In
addition, the **OMNI** input can be used to add an omni-directional source
(sound coming from everywhere in 3D space).

The **AZ** and **ELEV** CV rows are each normalled from left to right: a jack
with nothing patched reads the signal of the nearest patched jack on its left.

**AZ** and **ELEV** have finite ranges of ±180° and ±90° respectively, although
spinning the sources is still possible with [Spin](spin.md) or by patching a
ramp LFO to their CV input.

**AMB** is the output encoded ambisonic signal. The switch next to it selects
its order (1, 2, 3). Increasing the order encodes the sound field at a higher
spatial resolution, which results in more channels (4, 9, 16) carried by the
output polyphonic cable.

The screen on the panel shows the directions of the sources being encoded,
labelled by input slot (a source carried by a polyphonic cable also has its
channel in the label, e.g., `3|2`). Different view modes (projections) are
available via the context menu.

## Polyphonic inputs and CV broadcasting

Each source input jack can also take a polyphonic cable (up to 16 sources
per input jack, 64 sources in total).

The **AZ** and **ELEV** CV inputs also accept polyphonic cables. Their channels
are read one per source channel of the same input slot. Monophonic CV signals
are broadcast to all source channels of that slot. If the polyphonic CV signal
has fewer channels, the remaining source channels receive no CV (0 V) and their
direction is given by the knobs alone.

Normalled CV inputs work with polyphonic cables as well: a jack with nothing
patched reads the whole signal of the nearest patched jack on its left,
channel per channel in the same way.

## Azimuth sign (Ambisonics conventions)

By default, the sign of the azimuth angle is positive and follows the ambisonic
convention, i.e., a positive angle turns the source to the left. The sign can be
flipped for both the knobs and CV inputs via the context menu for a more
intuitive behaviour (turning the knob right moves the source to the right).

## Source levels

Every source is encoded at unity gain: nothing is attenuated to make room for
the other sources. The levels of the input sources therefore have to be set
before this module, as many loud sources sum to a loud sound field. The
**OMNI** input is added to the omni channel at that same gain, with all the
channels of a polyphonic cable summed.

## Technical specifications

- **Width**: 10 HP
- **Inputs**:
  - 4 directional sources (polyphonic, up to 16 channels each)
  - OMNI (omni-directional source)
  - CVs: AZ and ELEV per source (bipolar)
- **Outputs**:
  - AMB
- **Parameters**:
  - AZ (±180°) and ELEV (±90°) knobs per source
  - Ambisonic order switch (1, 2, 3)
- **Context menu**:
  - Display options: 3D view mode (`XY/Z projections` by default), source label
    size (100% by default)
  - Flip azimuth sign (off by default)
