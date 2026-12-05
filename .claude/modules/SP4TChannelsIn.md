# SP4TChannelsIn Module

## Description

A multi-channel Ambisonic encoder.

The counterpart of [Channels Out](SP4TChannelsOut.md): it takes up to 16 input
channels, each given a direction, and encodes them into one ambisonic signal.
A surround mix, a set of microphone feeds or any bundle of channels whose
directions are known becomes a sound field that the rest of the plugin can
rotate, process and decode again.

The channel table, its layout presets and the 3D view are the ones of Channels
Out, down to the editing rules: only what is listed below differs.

## Specifications

Same as Channels Out, except:

- 16 audio jack inputs, one per channel (1 to 16)
- 1 POLY audio jack input (polyphonic): a channel reads its own jack when one
  is patched and the matching channel of this cable otherwise
- 1 AMB Ambisonic jack output (polyphonic)
- 1 three-position switch: Ambisonic order (1, 2, 3) of the encoded signal, as
  in Source4 In. Default: 1st order.
- 16 LEDs, one per channel input jack
- Right-click menu options:
  - layout preset (as in Channels Out)
  - LFE channels: added to the omni (W) channel (default), or ignored
  - 3D view mode (as in Channels Out)
  - source label size (choice of 60, 80, 100 or 120%, as in Stereo In)
  - show current page only (off by default, as in Channels Out)
- No decoding options: there is nothing to decode.

## Panel design

The design of the panel is done in the SP4TChannelsIn SVG files. It is the
mirror of Channels Out:

- The 16 channel jacks and the POLY jack move to the left, keeping the 2 x 8
  grid, the numbering and the LED placement. They carry no grouping block
  behind them: they are inputs.
- The screens, the layout display and the channel table move to the right, by
  the width of the jack block.
- The bottom row of the screen column reads POLY, then the page controls, then
  a grouping block holding the order switch and the AMB output. The order
  switch wears its 1 / 2 / 3 labels on its right, as the other encoders do
  (2026-12-04, they were on its left until then), 0.797 mm from the far edge
  of the switch. The switch moved left with them, to 49.507, so that the
  switch and its labels stand as far from the left edge of the block as the
  jack does from the right (1.507 mm either side), with the gap between the
  two in the middle.

Both panels show the four page LEDs on a 2 x 2 block, and both put the layout
arrows outside their buttons, as the page ones are. All four buttons are
`SP4TActionButton`, the variant with no lit state (as in Channels Out).

## Implementation

### The channel table

`sp4t::ChannelLayout` (`src/ChannelLayout.hpp`) holds everything the two
modules share: the three blocks of 16 parameters (azimuth, elevation, state),
the layout presets, the table widget, the layout display and the screen note.
A module owns a `ChannelLayout` and hands it to the widgets, so neither module
knows the other's parameter ids. Anything that should behave the same in both
belongs there rather than in either module -- the UI state included: the page
on show, the preset the layout came from and the "show current page only"
setting all live on the layout and are saved by its `toJson()`, which is why
the three modules get that menu item for the cost of one line each.

### Encoding

`sp4t::AmbiEncoder` does the work, with one source per *directional* channel:
the sources are packed from index 0 and their directions set again on every
control tick, so editing an angle in the table moves the source. Post-scaling
is off, as in Source4 In: every channel encodes at unity and nothing is
attenuated to make room, which leaves the levels to the patch.

The order comes from the panel switch, not from the layout: unlike Channels
Out, which is capped by what its layout can carry, an encoder can be asked for
any order.

### LFE

A channel marked LFE has no direction to encode from. By default its signal is
added to the omni (W) channel, which is where a non-directional signal belongs
and exactly what the "omni (W)" LFE feed of Channels Out takes back out; the
menu can ignore it instead. All the LFE channels are summed together first.

### LEDs

The 16 channel LEDs show the peak of the channel *inputs*, with the settings
of the other modules' signal LEDs. The 4 page LEDs behave as in Channels Out.

The module follows the idle behaviour of the plugin: it encodes as soon as any
channel or the POLY jack is patched, whether or not the output is.
