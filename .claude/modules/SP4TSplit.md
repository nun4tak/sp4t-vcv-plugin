# SP4TSplit Module

## Description

Ambisonic channel split.

Splits an input ambisonic signal (multi-channel, polyphonic cable) into multiple
single-channels.

It is exactly what does VCV Rack's
[Split](https://library.vcvrack.com/Fundamental/Split) module, here with a panel
that is specific to ambisonic signals. ACN ordered Ambisonic channels are
arranged on the panel as a grid, from top-left to bottom-right.

The Ambisonic order each channel belongs to is shown by a small number, 0 to
3, beside the first channel of that order (2026-12-05). The channel cells that
used to carry it, their opacity encoding the order, are gone: the grid reads
more cleanly without them.

## Specifications

- Width: 6 HP
- 1 AMB Ambisonic jack input (polyphonic)
- 16 CV jack outputs (single-channel splitted ambisonics)
- 16 lights

## Panel design

The design of the panel is done in the SP4TSplit SVG files.

## Implementation

The implementation is straightforward, it is simply channel routing.

The lights have the same settings than in the Gain module.

The channels the input does not carry are left at 0 V, as VCV Rack's Split does.
Routing keeps no state, so with nothing plugged into the AMB input the outputs
and the lights are zeroed once and the per-sample work stops.

The LEDs sit in the top-left corner of each channel of the grid, in the gap
before its spherical harmonic drawing. Their glow is shortened as in the Gain
module, the spacing being tight. (They were placed against the channel cells,
which have since gone -- see the note above.) 
