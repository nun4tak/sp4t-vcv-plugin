# SP4T XFade

```{image} ../images/modules_exported/SP4T-XFade.png
:alt: SP4T XFade
:class: module-panel
```

*Crossfades between two sound fields.*

A crossfader mixing two input ambisonic sound fields A and B. **MIX** runs from
A alone, fully left, to B alone, fully right.

The mixer fades each of the ambisonic channels within the A and B signals by
the exact same amount (according to **MIX**) so the spatial directions encoded
in each of the ambisonic signals stay consistent. If A and B have different
ambisonic orders, the order of the output **AMB** is the higher order of the
two.

The **MIX** CV input accepts both unipolar and bipolar CV and the trim knob is
an attenuverter:

- Full scale unipolar CV signal (0 to +10 V), main knob full left (or full
  right) and trim knob full right (or full left): fading goes from full A to B
  (or from full B to A)
- ±5 V CV signal, main knob at centre and trim knob wide open: moves the mix
  from the centre to either end.

The switch on the panel allows choosing the crossfade curve between equal
power and linear.

## Technical specifications

- **Width**: 4 HP
- **Inputs**:
  - AMB A, AMB B
  - CV: MIX (unipolar)
- **Outputs**:
  - AMB
- **Parameters**:
  - MIX (A to B) knob, with an attenuverter
  - Crossfade curve switch (equal power or linear)
