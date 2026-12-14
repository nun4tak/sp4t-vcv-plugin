# SP4T Smear

```{image} ../images/modules_exported/SP4T-Smear.png
:alt: SP4T Smear
:class: module-panel
```

*Decorrelates the channels of a polyphonic signal.*

Makes the channels less alike without changing what each of them sounds like. On
an ambisonic signal it widens and blurs the image. It also works on any
polyphonic cable.

```{admonition} The problem of correlated sources in a sound field
:class: note

Encoding the same audio signal at several directions at once, e.g., one mono
signal patched into several source inputs of an encoder, does not make the sound
come from all of them. The copies being identical, they sum into one source
heard somewhere between those directions, their tone changes as the directions
move (comb filtering), and two copies in opposite directions cancel most of what
carries their direction.
The analysers are misled in the same way, [Follow](follow.md) tracking a
direction halfway between the copies and [Power Map](power-map.md) placing its
peak there as well. Smearing the copies before they are encoded, on the
polyphonic cable feeding a source input of [Source4 In](source4-in.md) or the
**POLY** input of [Channels In](channels-in.md), makes them independent enough
to be heard and analysed as separate sources.
```

Two algorithms are available via the context menu:

- **Velvet noise** (default): spreads each channel over a few tens of
milliseconds through some sparse pattern (no latency).
- **Time-frequency**: takes the channels apart band by band instead, which is
finer and lets transients pass untouched (~35 ms latency, more CPU-hungry).

For the velvet noise algorithm, a frequency threshold can be set via the context
menu as well: the bass frequencies below that threshold are left untouched.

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
