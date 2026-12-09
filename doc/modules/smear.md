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
  - POLY (any polyphonic signal)
  - CV: AMOUNT (unipolar)
- **Outputs**:
  - POLY
- **Parameters**:
  - AMOUNT (0–1, default 0.5) knob, with a trim
- **Context menu**:
  - Decorrelator (`velvet noise` — the default, `time-frequency`)
  - Bass split (off, 100 Hz, 200 Hz — the default, 400 Hz, 800 Hz), for
    `velvet noise` only
  - Bypass transients (off by default), for the `time-frequency`
    decorrelator only
  - Compensate level (off by default)
