# SP4T Smear

```{image} ../images/modules_exported/SP4T-Smear.png
:alt: SP4T Smear
:class: module-panel
```

*Decorrelates the channels of a polyphonic signal.*

Makes the channels less alike without changing what each of them sounds like. On
an ambisonic signal it widens and blurs the image. It also works on any
polyphonic cable.

Two algorithms are available via the right-click menu:

- **Velvet noise** (default): spreads each channel over a few tens of
milliseconds through a sparse pattern of its own (no latency).
- **Time-frequency**: takes the channels apart band by band instead, which is
finer and lets transients pass untouched (~35 ms latency, more CPU-hungry).

For the velvet noise algorithm, a frequency threshold can be set via the
right-click menu: the bass frequencies below that threshold are left
untouched.

## Technical specifications

- **Width**: 4 HP
- **Inputs**:
  - polyphonic
  - AMOUNT CV
- **Outputs**:
  - polyphonic
- **Parameters**:
  - AMOUNT knob (0–1, default 0.5), with a trim
- **Context menu**:
  - Decorrelator
  - Bass split
  - Bypass transients
  - Compensate level
