# SP4T Gain

```{image} ../images/modules_exported/SP4T-Gain.png
:alt: SP4T Gain
:class: module-panel
```

*Sets the gain of each ambisonic channel.*

The 16 ambisonic channels (up to 3rd order) are laid out as a grid from top-left to
bottom-right (ACN order), each with its own gain.

```{admonition} For experimental purposes only
:class: warning

Ambisonic channels are not like regular "speaker" audio channels! Changing the
gain of single channels here affects the spatial image of the sound field.

To change the intensity of the sound field in arbitrary directions, first
decode the ambisonic signal into directional audio channels with
[Channels Out](channels-out.md) (SAD decoder), apply the gains to those and
then encode them back with [Channels In](channels-in.md), using the same
layout.

Other SP4T modules like [Blur Sharp](blur-sharp.md) apply gains per ambisonic
order, which changes the sound field in a predictable way.
```

## Technical specifications

- **Width**: 10 HP
- **Inputs**:
  - AMB
  - CVs: one per ambisonic channel (unipolar), each normalled to +5 V so
    that the gain is the knob's own with nothing patched
- **Outputs**:
  - AMB
- **Parameters**:
  - 16 gain knobs (0–2x), one per ambisonic channel
