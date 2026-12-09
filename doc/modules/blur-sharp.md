# SP4T Blur Sharp

```{image} ../images/modules_exported/SP4T-Blur-Sharp.png
:alt: SP4T Blur Sharp
:class: module-panel
```

*Blurs or sharpens the sound field.*

Changes how sharply the field is drawn without changing the ambisonic order (the
output signal has as many channels as the input signal).

**AMOUNT** controls blur vs. sharpen: left blurs, right sharpens and the middle
passes the signal through untouched.

Blurring reduces the apparent spatial resolution of the sound field and makes it
more uniform (full left = omni-directional) while sharpening does the opposite
and narrows the spatial image (full right = almost only directional). This
module is similar to a DJ-style filter (low-pass vs. high-pass), but instead of
filtering the frequencies of an audio signal, it filters the directions of an
ambisonic-encoded sound field.

Blurring is achieved by fading the higher-order ambisonic (HOA) channels until
only the first W channel (omni-directional) is left. To prevent the output
signal from getting too quiet, the gains of the lower-order channels are
increased as the higher orders fade. A trade-off is made between full
compensation (preserving the energy of the sound field) and no compensation at
all, which also avoids the output signal getting too hot and clipping.

The **SLOPE** control is used only when blurring; it sets how wide the fade
between HOA channels is, from nearly step-like muting to a soft progression. It
also has no effect on a 1st-order ambisonic signal.

## Technical specifications

- **Width**: 4 HP
- **Inputs**:
  - AMB
  - CVs: AMOUNT (bipolar), SLOPE (unipolar)
- **Outputs**:
  - AMB
- **Parameters**:
  - AMOUNT (−100% blur to +100% sharpen, default 0) knob, with an attenuverter
  - SLOPE (0.25 to the order of the input, default 1) knob
