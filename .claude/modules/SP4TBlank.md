# SP4TBlank Module

## Description

Resizable blank panel.

Fills a gap in the rack with a panel in the colours of the other SP4T modules,
carrying the Ambisonic logo in the middle of it and the `\nu.na.tak\` brand
name at the bottom, where the other panels have theirs. It has no audio, no CV
and no controls.

Like VCV Core's blank panel, it is resized by dragging either edge, in whole
HP. The width is saved with the patch.

## Specifications

- Width: 6 HP when placed, 1 HP at the narrowest, no upper limit
- No parameters, jacks or lights
- No right-click menu entries of its own

## Panel design

There is no panel SVG for this module: the width is not known until the module
is placed, so the module widget fills the background itself (`#D8DBDF` light,
`#2A2E35` dark, the panel colours of every other module) and draws the usual
`PanelBorder` over it.

The artwork is three pieces, all in `res/components/` with a `-dark` variant
each. `SP4TAmbisonicLogo.svg` is the Ambisonic logo of the manual
(`doc/images/AmbisonicLogo.svg`), 5 mm across and in the grey the panels draw
their line art in (#737a83 light, #61676f dark). That size is what a panel of
2 HP leaves: the two resize handles each take a third of it there, and the
logo stands between the grooves they draw, clear of both. What it fills is
stroked in the same colour, 0.15 mm, so that its thinnest crescents still
hold up at a size that is about 15 px with Rack at zoom 1; the drawing is
scaled to leave room for that stroke inside the 5 mm, which the framebuffer
the widget puts it in would otherwise clip. `SP4TBrand.svg` and
`SP4TBrandShort.svg` are the `\nu.na.tak\` and `\n.tk\` texts of the other
panels at their own size (21.83 x 3.16 and 11.28 x 3.16 mm), cropped to the
ink: they are paths of exported panels, where the font is already converted to
paths, which is what keeps the glyphs identical to every other panel.
`res/proto/blank/make_blank_art.py` writes all six, and is not needed again
unless the logo, the brand text or its size changes.

The logo's overlapping circles are cut into the regions they actually fill on
the way, with Inkscape: it is drawn as six circles filled even-odd, and Rack
has no fill rule to draw that with. Rack works out whether a subpath is a hole
by counting what a ray cast from it crosses, which holds only as long as the
subpaths do not cross each other, and the logo came out of it as a plain disc.
Repeated exclusion, two paths at a time, leaves the same picture in regions
that no longer overlap. All six at once would not: that keeps the parts
covered exactly once, not the parts covered an odd number of times.

The logo is centred on the panel, horizontally and vertically, and left out of
a panel narrower than it plus 1 mm of air on either side, i.e. at 1 HP alone.

The brand text goes where it goes on the other panels, which the resizing
turns into four cases: the full text centred between the bottom screws from
8 HP up (SP4T Rotate and wider), the short one in the same place at 7 HP,
where the screws leave no room for the full one, and below that -- where the
right-hand screws are gone -- the text against the right edge, full at 6 HP
(SP4T Flip) and short at 4 and 5 HP (SP4T Smear). A panel of 3 HP or less
carries none. Its bottom sits 2.382 mm above the bottom edge whatever the
width, the air the other panels leave under theirs.

Screws follow the plugin's rule, which the resizing turns into three cases:
one HP in from the left edge, with the right-hand pair only on a panel wider
than 6 HP, and one centred column on a panel of 2 HP or less, where that inset
does not fit.

## Implementation

`SP4TBlank` is a `Module` whose only state is `int width`, in HP, saved as
`"width"` by `dataToJson()` and clamped to the minimum on the way back in.

`SP4TBlankResizeHandle` is VCV Core's `ModuleResizeHandle`: on a drag it
computes the new box, rounds the width to whole HP, moves the module as well
when the left handle is the one being dragged, and keeps the new box only if
`RackWidget::requestModulePos()` accepts it. A resize is not pushed onto the
undo history, as on Core's blank panel.

Each handle draws one faint groove down its middle, where Core's blank draws a
pair of them: a hairline in #bbbfc3 on a light panel and #1a1e25 on a dark one,
the grey the panels fill the rectangle behind a group of jacks with, read from
`settings::preferDarkPanels` at draw time since the handle is not cached in a
framebuffer. It stops one HP plus 2 mm short of either end, which keeps it off
the screws and, on the right-hand handle, off the brand text.

A handle is one HP wide, as on Core's blank, unless the panel is narrow enough
that two of them would leave nothing in the middle to drag the module by: it is
then a third of the panel. This is what lets the panel go down to 1 HP, which
Core's does not (its minimum is 3 HP).

The widget constructor takes the width from the module when there is one, as
VCV Core's blank panel does, and not only `step()`. `RackWidget::fromJson()`
creates the engine module, loads its data, creates the widget and then places
it with `setModulePosForce()`, which shoves aside whatever the box overlaps. A
width applied in the first `step()` comes too late: the box is still the
default width while the rack is being filled, so reloading a patch moved every
module to the right of a narrower blank.

`SP4TBlankWidget::step()` is then where the panel, the handles and the screws
are given the width the module holds. The logo and the brand text each sit in
a `FramebufferWidget` of their own, which is what moves when the panel is
resized, so the artwork itself is rasterised once -- the brand only redrawn
when the width crosses from one variant to the other.
