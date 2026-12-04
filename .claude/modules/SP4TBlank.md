# SP4TBlank Module

## Description

Resizable blank panel.

Fills a gap in the rack with a panel in the colours of the other SP4T modules,
carrying the `\nu.na.tak\` brand name standing on end in the middle of it. It
has no audio, no CV and no controls.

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

The one piece of artwork is `res/components/SP4TBrandVertical.svg` (and its
`-dark` variant): the brand text of the other panels, rotated a quarter turn
counter-clockwise so that it reads bottom to top, half as large again as it is
between the bottom screws elsewhere (a 6 mm font, 4.74 x 32.75 mm). It is the
path of an exported panel, where the font is already converted to paths, with
the rotation and the scale baked into its `transform` and the document cropped
to the text. `res/proto/blank/make_brand_art.py` writes it, and is not needed
again unless the brand text or its size changes.

The text is centred on the panel, horizontally and vertically, and left out of
a panel narrower than the text plus 1 mm of air on either side, i.e. below
2 HP.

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

Each handle draws one arrow halfway up itself, pointing out of the panel,
where Core's blank draws a pair of vertical grooves (2026-12-04: Benoit found
the lines unattractive). It is the triangle the other panels draw beside a
normalled jack -- 1.5 mm on a side, as in Source4 In -- in the grey of the
panel line art, #737a83 light and #61676f dark, read from
`settings::preferDarkPanels` at draw time since the handle is not cached in a
framebuffer.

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
are given the width the module holds. The brand text sits in a `FramebufferWidget`
of its own, which is what moves when the panel is resized, so the text itself
is rasterised once.
