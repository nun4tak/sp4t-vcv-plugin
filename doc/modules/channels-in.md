# SP4T Channels In

```{image} ../images/modules_exported/SP4T-Channels-In.png
:alt: SP4T Channels In
:class: module-panel
```

*Encodes up to 16 channels of a layout into one ambisonic sound field.*

The counterpart of [Channels Out](channels-out.md), and its mirror image on
the panel: 16 input jacks down the left, numbered 1 to 16, and the ambisonic
output at the bottom right. Each channel is given a direction, and the module
encodes whatever arrives on it as a source coming from there — so a surround
mix, a set of microphone feeds or any bundle of channels whose directions you
know becomes a sound field you can rotate, process and decode again.

The **POLY** input takes all the channels on one cable. A channel reads its own
jack when something is patched into it and falls back to the matching channel
of the polyphonic cable otherwise, so the two can be mixed freely — patch
POLY for the bulk and override single channels as needed.

The layout is the same table, with the same presets, as Channels Out: **LAYOUT**
and its buttons step through them, **PAGE** turns the four rows of the table,
and each row holds the channel's **AZ**, **ELEV** and **LFE**. The rules for
editing it are described [there](channels-out.md) and are identical here, as
are the screen options of the right-click menu; the 3D screen shows where each
channel is taken to be, rather than where it is sent.

The switch next to the output selects the order (1, 2, 3) of the encoded
signal, as on [Source4 In](source4-in.md): a higher order carries the
layout more sharply and costs more channels on the cable (4, 9, 16). Note that
it does not default to the highest — a 7.1.4 layout encoded at 1st order
throws most of its detail away, so set it to suit.

An LFE channel has no direction to be encoded from. By default it is **added
to the omni (W) channel**, which is where a non-directional signal belongs and
exactly what Channels Out's own "omni (W)" LFE feed takes back out; the
right-click menu can **ignore** it instead. Every channel encodes at unity, as
the sources of Source4 In do: nothing is attenuated to make room, so mind the
levels when many channels carry loud material at once.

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
