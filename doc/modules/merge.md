# SP4T Merge

```{image} ../images/modules_exported/SP4T-Merge.png
:alt: SP4T Merge
:class: module-panel
```

*Builds an ambisonic signal from separate channels.*

The counterpart of [Split](split.md), equivalent to VCV's
[Merge](https://library.vcvrack.com/Fundamental/Merge) with an ambisonic panel.
The switch sets the order of the output (1, 2, 3). Inputs with nothing patched
are 0 V and inputs beyond the chosen order are ignored.

## Technical specifications

- **Width**: 6 HP
- **Inputs**:
  - 1 to 16, one per ambisonic channel
- **Outputs**:
  - AMB
- **Parameters**:
  - Ambisonic order switch (1, 2, 3)
