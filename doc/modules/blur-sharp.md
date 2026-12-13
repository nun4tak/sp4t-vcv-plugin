# SP4T Blur Sharp

```{image} ../images/modules_exported/SP4T-Blur-Sharp.png
:alt: SP4T Blur Sharp
:class: module-panel
```

*Blurs or sharpens the sound field.*

This module changes how sharply the input sound field **AMB** is localised,
without changing its ambisonic order: the output signal has as many channels as
the input one.

**AMOUNT** sets blur against sharpen: left blurs, right sharpens, and the middle
passes the signal through untouched. It has a trim (attenuverter) and a bipolar
CV input.

Blurring reduces the apparent spatial resolution of the sound field and makes it
more uniform (full left = omni-directional), while sharpening does the opposite
and narrows the spatial image (full right = almost only directional). This
module is similar to a DJ-style filter (low-pass vs. high-pass), but instead of
filtering the frequencies of an audio signal, it filters the directions of an
ambisonic-encoded sound field.

```{admonition} One gain per ambisonic order
:class: note

Both sides of **AMOUNT** apply one gain per ambisonic order, i.e., one gain
shared by all the channels of that order. The result thus acts on the sound
field as a whole, regardless of its content (a point source vs. a diffuse
background) and how it is oriented.
```

## Blurring

Blurring fades the higher-order ambisonic channels until only the W
(omni-directional) channel is left. A gain compensation is applied here to the
lower-order channels as the higher ones are fading. This compensation is only
partial, i.e., it does not fully preserve the overall energy of the sound field:
full compensation would push the channels of the output **AMB** loud enough to
clip, especially with synthetic sound fields.

**SLOPE** sets how wide the fade between the orders is, from nearly step-like
muting to a soft progression. It has no effect with a 1st-order ambisonic input
signal.

## Sharpening

Sharpening is the opposite ramp: the gain rises with the ambisonic order, so the
lower orders are attenuated and the top one is left at unity. No gain
compensation here: the overall level drops as the amount rises, as it does on a
high-pass filter.

Full right keeps some of the W channel rather than removing it, which keeps the
level from collapsing (applying further gain reduction would barely sharpen the
spatial image while degrading its spatial accuracy).

**SLOPE** has no effect on sharpening.

## Technical specifications

- **Width**: 4 HP
- **Inputs**:
  - AMB
  - CVs: AMOUNT (bipolar), SLOPE (unipolar, no trim)
- **Outputs**:
  - AMB
- **Parameters**:
  - AMOUNT (−100% blur to +100% sharpen, default 0) knob, with an attenuverter
    for its CV input
  - SLOPE (0.25 to 3, default 1) knob, capped at the order of the input signal
