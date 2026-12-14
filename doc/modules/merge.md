# SP4T Merge

```{image} ../images/modules_exported/SP4T-Merge.png
:alt: SP4T Merge
:class: module-panel
```

*Builds an ambisonic signal from separate channels.*

The counterpart of [Split](split.md), equivalent to VCV's
[Merge](https://library.vcvrack.com/Fundamental/Merge) with an ambisonic panel.
The 16 ACN (AmbiX) input channels are arranged as a grid, from top-left to
bottom-right. They are merged into the **AMB** output ambisonic signal following
that AmbiX convention (note that no channel normalization is done here, this
module assumes that the input channels are already SN3D normalized). The switch
sets the order of the output (1, 2, 3). Inputs with nothing patched are 0 V and
inputs beyond the chosen order are ignored.

## Technical specifications

- **Width**: 6 HP
- **Inputs**:
  - 1 to 16, one per ambisonic channel
- **Outputs**:
  - AMB
- **Parameters**:
  - Ambisonic order switch (1, 2, 3)
