# SP4T Source4 In

```{image} ../images/modules_exported/SP4T-Source4-In.png
:alt: SP4T Source4 In
:class: module-panel
```

*Ambisonic encoder for up to four point sources, or 64 with polyphonic cables.*

One column per source (input at the bottom), each with its own **AZ** and
**ELEV** knobs and CV inputs. In addition, the **OMNI** input can be used to add
an omni-directional source (sound coming from everywhere in 3D space).

A source input also takes a polyphonic cable (up to 16 sources per column, 64 in
total). The **AZ** and **ELEV** CV inputs are read channel per channel, so a
polyphonic CV spreads the channels of a column over as many directions, while a
monophonic one — or the knob on its own — sends them all to the same place.
Channels past the end of a shorter CV stay on the knob direction.

Each CV row is normalled from left to right: a jack with nothing patched takes
the signal of the nearest patched jack on its left.

The switch next to the **AMB** output selects the order (1, 2, 3) of the encoded
ambisonic signal. Increasing the order encodes the sound field at a higher
spatial resolution, which results in more channels (4, 9, 16) carried by the
output polyphonic cable.

The sign of the azimuth angle can be flipped for both the knobs and input CVs
via the right-click menu: the default sign follows the ambisonic convention (a
positive angle turns the source to the left) while the flipped sign may be more
intuitive (turning the knob right moves the source to the right).

The screen shows the positions — directions — of the sources being encoded,
labelled with the number of the input they come from. A source carried by a
polyphonic cable also has its channel in the label: `3|2` is the second channel
of input 3. Different view modes are available via the right-click menu,
which also scales the source labels.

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
