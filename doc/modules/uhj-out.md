# SP4T UHJ Out

```{image} ../images/modules_exported/SP4T-Uhj-Out.png
:alt: SP4T UHJ Out
:class: module-panel
```

*Decodes the sound field to the two-channel UHJ format.*

This module turns the input sound field **AMB** into the two-channel
[UHJ format](https://en.wikipedia.org/wiki/Ambisonic_UHJ_format), carried by the
**L** and **R** outputs.

Unlike [Stereo Out](stereo-out.md), which decodes only to two virtual speakers
in front of the listener, this module "decodes" the whole horizontal sound
field (front, left, right and rear). Unlike [XY-MS Out](xy-ms-out.md), which
picks up the rear with the rear lobes of figure-8 virtual microphones, here the
rear is folded back into the front stage by a wide-band +90° phase shift, so it
adds to the front instead of cancelling against it.

Undecoded, UHJ has two noticeable effects:

- Played as plain stereo, front and side sources are sharply imaged and the
  stage can sound wider than the speakers themselves (the so-called "super
  stereo" effect). Rear sources folded into the front stage sound less sharply
  located.
- The mono sum has no comb filtering. It is a single, slightly front-oriented
  pickup, in which a rear source is about 5 dB quieter than the same source in
  front.

Like the other two-channel (stereo) decoder modules, this module has no
orientation control. To aim the field, turn it with [Rotate](rotate.md) before
this module.

```{admonition} 1st-order, horizontal ambisonic channels
:class: note

The module takes an input signal of any order but uses only the first-order
horizontal channels (W, X and Y). Height and everything above first order are
discarded.
```

```{admonition} UHJ is a surround format (C-format)
:class: note

Going from B-format to UHJ is strictly speaking an *encoding*: UHJ carries a
sound field rather than feeding speakers. There is no UHJ decoder to follow it
here, so this module simply ends an ambisonic chain, as
[Stereo Out](stereo-out.md) and [Ears Out](ears-out.md) do.
```

## Output level

A fixed make-up gain of 2 is applied to both channels, which brings a front
source within half a decibel of what [Stereo Out](stereo-out.md) decodes the
same source to.

## Technical specifications

- **Width**: 4 HP
- **Inputs**:
  - AMB
- **Outputs**:
  - L, R
