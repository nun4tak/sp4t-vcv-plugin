# SP4T Channels Out

```{image} ../images/modules_exported/SP4T-Channels-Out.png
:alt: SP4T Channels Out
:class: module-panel
```

*Decodes the sound field to a layout of up to 16 output channels.*

This module is the counterpart of [Channels In](channels-in.md): it decodes the
input sound field **AMB** into a set of channels of direction angles **AZ**
(azimuth) and **ELEV** (elevation) distributed following a given **LAYOUT** (one
direction per channel), either predefined or custom. A channel may represent
either a virtual speaker or a virtual microphone, depending on the decoding
method (see below).

Each of the 16 channels has its own output jack, numbered 1 to 16. The **POLY**
output carries all of them on one polyphonic cable, in the same order, with as
many channels as the highest channel in use.

The channel directions are typed in via the table on the panel and are not meant
to be modulated here (no CV input). For decoding moving directions, turn the
whole field with [Rotate](rotate.md) before this module. What this module
provides instead is precision.

The screen on the panel shows the directions of the channels, labelled by
channel number. Different view modes (projections) are available via the context
menu, where it is also possible to configure which channels are displayed (all
channels or only the ones of the current page).

```{admonition} Patch ideas
:class: tip, dropdown

The channels can be sent to a real or virtual surround speaker system, through
Rack's audio module and an audio interface.

This module can also be patched together with its
[Channels In](channels-in.md) counterpart, i.e., first decode an ambisonic
signal into directional audio channels here (SAD decoder), patch those
channels as desired (with third-party modules) then encode them back with
Channels In, using the same layout.

SAD is the decoding method to use for such a round trip. With the same layout
on both Channels Out and Channels In modules, spread evenly over the whole
sphere (a t-design or a regular solid) and an order that layout supports,
the sound field comes back as it was (up to an overall gain). Degrading the
sound field on the round trip (e.g., with a lower ambisonic order and/or fewer
channels in between) may also give interesting, "spatial lo-fi" effects.
```

```{admonition} Decoding to more than 16 channels
:class: warning, dropdown

This module decodes to at most 16 channels, and does no bass management or
distance compensation. For a larger system, or for those corrections, decode
outside of VCV Rack with dedicated tools instead.
```

## Channel layouts

### Pre-defined layouts

The table below shows all pre-defined layouts grouped per category (rings,
regular solids, families of surround systems, etc.).

| Preset | # Channels | Family |
|---|---|---|
| Stereo, LCR, Quad | 2, 3, 4 | the usual front pairs and a quadraphonic square |
| 5.0, 5.1, 7.0, 7.1 | 5 to 8 | SMPTE channel order: L R C LFE Ls Rs … |
| 5.1.4, 7.1.4 | 10, 12 | the same, with four height channels at 45° |
| Hexagon, Octagon, Ring 12, Ring 16 | 6 to 16 | horizontal rings, first channel dead ahead |
| Tetrahedron, Octahedron, Cube, Icosahedron | 4, 6, 8, 12 | regular solids, for full-sphere systems |
| T-design 1 to 5 | 2, 4, 6, 12, 12 | spherical t-designs, every degree that fits in 16 channels |

### T-design layouts

The **T-design** presets are sets of directions distributed as evenly as
possible over the sphere.

The degree of a design represents how even that distribution is: a decoder built
on a design of degree *t* is exact (no directional error, wherever the source
is) up to ambisonic order *t*/2, rounded down. For example:

- Degree 5 is the highest design that fits in 16 channels, with 12 directions,
so these presets go no further than 2nd order.
- Degree 1 is the smallest of them: two directions, one straight ahead and one
behind.

### Layout aliases

Some presets provide the same layout under two different names, e.g.,

- Several categories can share common distributions (e.g., tetrahedron and
degree-2 design)
- Consecutive T-design degrees may hold the same directions (e.g., the degree-4
and degree-5 designs are the same twelve directions).

Those duplicate layouts are kept for completeness.

Some layouts share the same directions but assign them to the channels in a
different order (e.g., octahedron vs. degree-3 design), so those are kept as
two layouts.

### Custom layouts

The table on the module panel shows the directions of the 16 channels (and
their LFE status, see below), four at a time. All cell columns can be
edited, except the channel number. Each row is one channel:

- **AZ** and **ELEV** are the direction of the channel, in degrees — azimuth
  positive to the left, elevation positive upwards. Type a value and press
  Enter. Setting one of the two on an unused channel sets the other to zero (a
  direction needs both).
- **LFE** turns the channel into an LFE feed, which has no direction of its
  own. Click it, or press Space once it has the focus. Turning it off again
  restores the angles the channel had.
- Emptying a field, or "Clear channel" in the row's context menu, marks the
  channel as unused: it then shows `---` and stays silent, even when channels
  above it are in use.

Tab and Shift-Tab move along the angle fields, skipping the LFE rows and
turning the page at either end. Out-of-range values are clamped and anything
unparsable is ignored.

## Low-Frequency Effects (LFE) channels

LFE channels are used to feed subwoofers in surround systems.

**LFE feed** (context menu) assigns the channels marked as "LFE" in the table as
silent by default, or as the omni-directional (W) channel of the input ambisonic
signal after passing it through a 120 Hz low-pass filter.

Every LFE output channel carries the same signal.

## Decoding methods

The decoder runs in the time domain and adds no latency. Three methods are
available via the context menu:

- **AllRAD** (the default) maps the field onto a dense virtual array and pans
  that array onto the channels of the layout with VBAP. It is the most
  tolerant of an irregular or incomplete layout, and the one to keep unless
  there is a reason not to.
- **EPAD** preserves the energy of the field, which suits a regular layout.
- **SAD** is a sampling decoder, i.e., one virtual microphone per channel. The
  cheapest of the three and the least tolerant of an irregular or incomplete
  layout, but the one to use for a decode / encode round trip (see the patch
  ideas above).

**Max-rE weighting** (on by default, via the context menu) is a gain applied
per ambisonic order. It widens the main lobe of each channel a little and
lowers its side lobes: sources are localised less sharply at the centre of the
layout, but the image holds together better for a listener away from it.

```{admonition} Layout-dependent decoding order
:class: note

The decoding order is internally capped by what the layout can carry:
a horizontal ring needs 2N+1 channels for order N, a full-sphere layout
(N+1)². A 3rd-order signal on a quad layout is decoded at 1st order, and the
remaining input channels are not used.
```

## Dual-band decoding

**Dual-band decoding** (off by default, via the context menu) splits the input
signal at the **crossover frequency** (200 to 1600 Hz, 800 Hz by default) and
decodes each band its own way: the low band with amplitude matching, which is
what the ear uses for direction at those frequencies, and the high band with
energy matching. Each band has its own order and its own max-rE switch, so the
low one can be left broad and the high one sharp.

## Technical specifications

- **Width**: 14 HP
- **Inputs**:
  - AMB
- **Outputs**:
  - 1 to 16, one per channel of the layout
  - POLY, the whole layout on one polyphonic cable
- **Parameters**:
  - LAYOUT display (dropdown)
  - Table with CH, AZ, ELEV, LFE columns, one row per channel (4 pages of 4
    rows)
- **Context menu**:
  - Display options: show current page only (off by default), 3D view mode
    (`XY/Z projections` by default), source label size (100% by default)
  - Layout (`quad` by default)
  - Decoding method (`AllRAD` — the default, `EPAD`, `SAD`)
  - Max-rE weighting (on by default)
  - Dual-band decoding (off by default): crossover frequency (800 Hz), low and
    high band order (3rd), low and high band max-rE (both on)
  - LFE feed (`silent` — the default, `omni (W) below 120 Hz`)
