# SP4T Gain

```{image} ../images/modules_exported/SP4T-Gain.png
:alt: SP4T Gain
:class: module-panel
```

*A gain per ambisonic channel.*

The 16 ambisonic channels (up to 3rd order) are laid out as a grid from top-left to
bottom-right (ACN order), each with its own gain.

This module is mostly for convenience and for experimentation. Changing single
channels is not a spatially meaningful operation in general.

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
