# SP4T Mix3

```{image} ../images/modules_exported/SP4T-Mix3.png
:alt: SP4T Mix3
:class: module-panel
```

*Mixes up to three input ambisonic signals.*

This module sums the three input sound fields **AMB** 1 to 3 into one, carried
by the **AMB** output. Each input has its own level knob, trim (attenuator) and
a unipolar CV input. The maximum level is unity gain.

The level of one input ambisonic signal is applied equally to every of its
channels, so it changes the loudness of the sound field without affecting its
spatial image. Inputs encoded at different ambisonic orders can be mixed
together, the output carrying the highest order among them.

The screen shows the level of each ambisonic channel of each input after its
gain, one bar per channel in the colour of that input. Small ticks numbered 0 to
3 mark where each ambisonic order starts. **Display mode** (context menu) groups
the bars either by ambisonic channel (the default, the level of the output being
drawn over each group as a thin tick) or by ambisonic input.

## Technical specifications

- **Width**: 8 HP
- **Inputs**:
  - AMB 1 to 3
  - CVs: level per input (unipolar, each normalled to +10 V)
- **Outputs**:
  - AMB
- **Parameters**:
  - Level (0 to 1x, default 1x) knob per input, each with a trim for its CV
    input (0 to 100%, default 100%)
- **Context menu**:
  - Display mode (`group by ambisonic channel` — the default,
    `group by ambisonic input`)
