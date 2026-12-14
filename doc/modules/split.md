# SP4T Split

```{image} ../images/modules_exported/SP4T-Split.png
:alt: SP4T Split
:class: module-panel
```

*Splits an ambisonic signal into its separate channels.*

Equivalent to VCV's [Split](https://library.vcvrack.com/Fundamental/Split), with
an ambisonic panel. The input **AMB** is split into the 16 AmbiX (ACN, SN3D
normalized) output channels arranged as a grid, from top-left to bottom-right.
The output channels that are not covered by the input signal (order 1 or 2) stay
at 0 V.

## Technical specifications

- **Width**: 6 HP
- **Inputs**:
  - AMB
- **Outputs**:
  - 1 to 16, one per ambisonic channel
