# SP4T Channels In

```{image} ../images/modules_exported/SP4T-Channels-In.png
:alt: SP4T Channels In
:class: module-panel
```

*Encodes up to 16 channels of a layout into one ambisonic sound field.*

This module encodes up to 16 input channels, each with a direction given by
**AZ** (azimuth) and **ELEV** (elevation) angles. All those angles are defined
in a table (4 pages of 4 channel rows on the panel), corresponding to either a
predefined or custom **LAYOUT** (see [Channels Out](channels-out.md) for the
description of the predefined layouts).

The source directions can be edited directly in the table on the panel. Those
directions are not meant to be modulated here. For encoding moving sources, use
the [Stereo In](stereo-in.md) or [Source4 In](source4-in.md) encoders, which
both expose CV-controllable **AZ** and **ELEV**.

Each of the 16 channels has its own input jack on the left of the panel,
numbered 1 to 16. The **POLY** input takes all the channels on one polyphonic
cable (single input jacks take precedence over their corresponding channel in
**POLY**).

**AMB** is the output encoded ambisonic signal. The switch next to it selects
its order (1, 2, 3). Increasing the order encodes the sound field at a higher
spatial resolution, which results in more channels (4, 9, 16) carried by the
output polyphonic cable.

```{admonition} Output ambisonic order is fixed and user-defined
:class: warning, dropdown

The order of the output ambisonic signal is always specified by the switch
next to **AMB**, regardless of the **LAYOUT** of input directional channels.

Check that the order matches the layout. For example, a 7.1.4 layout encoded
at 1st order keeps little of its spatial detail.
```

The screen on the panel shows the directions of the channels being encoded,
labelled by channel number. Different view modes (projections) are available via
the context menu, where it is also possible to configure which channels are
displayed (all channels or only the ones of the current page).

```{admonition} Patch ideas
:class: tip, dropdown

This module can be used to encode common stereo or surround mixes into an
ambisonic signal. A set of microphone feeds could be encoded as well, although
encoding audio streams captured by real microphone setups usually requires some
correction.

One interesting use case for this module is to patch it together with its
[Channels Out](channels-out.md) counterpart, i.e., first decode an ambisonic
signal into directional audio channels with Channels Out (SAD decoder), patch
those channels as desired (with third-party modules), then encode them back
with Channels In, using the same layout.
```

## Low-Frequency Effects (LFE) channels

A channel marked as "LFE" in the table has no direction and is not encoded as a
directional source. By default, the LFE channels are summed and added to the
omni-directional (W) channel of the output ambisonic signal, which is also
where [Channels Out](channels-out.md) takes its own LFE feed from.
Alternatively they can be ignored (via the context menu).

## Channel levels

Every channel is encoded at unity gain, as the sources of
[Source4 In](source4-in.md) are: nothing is attenuated to make room for the
other channels. The levels of the input channels therefore have to be set
before this module, as many loud channels sum to a loud sound field.

## Technical specifications

- **Width**: 14 HP
- **Inputs**:
  - 1 to 16, one per channel of the layout
  - POLY, the whole layout on one polyphonic cable
- **Outputs**:
  - AMB
- **Parameters**:
  - Ambisonic order switch (1, 2, 3)
  - LAYOUT display (dropdown)
  - Table with CH, AZ, ELEV, LFE columns, one row per source
    (4 pages of 4 rows)
- **Context menu**:
  - Display options: show current page only (off by default), 3D view mode
    (`XY/Z projections` by default), source label size (100% by default)
  - Layout (`quad` by default)
  - LFE channels (`added to omni (W)` — the default, `ignored`)
