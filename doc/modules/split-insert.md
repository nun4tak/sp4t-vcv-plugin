# SP4T Split Insert

```{image} ../images/modules_exported/SP4T-Split-Insert.png
:alt: SP4T Split Insert
:class: module-panel
```

*Two effect inserts, one for the omni part of the field and one for the rest.*

The input is split into two components: the omni-directional component
(single-channel) goes through the top send and return, every directional channel
through the bottom ones (polyphonic cables), and the two are merged back into
the output. Patch an effect into either loop to process one without touching the
other (e.g., reverb on the omni part only). A send with nothing patched into its
return passes straight through.

Each loop has a gain before and after the effect, and a delay compensation in
samples: set it to the latency of the effect in that loop, and both the dry
signal and the other loop are held back to match.

## Technical specifications

- **Width**: 10 HP
- **Inputs**:
  - AMB
  - RETURN 1 and 2, one per insert
  - CVs: PRE 1 and 2 (unipolar, each normalled to +5 V), DRY/WET (unipolar)
- **Outputs**:
  - AMB
  - SEND 1 and 2, one per insert
- **Parameters**:
  - PRE (0–2x), POST (0–2x) and DELAY (0–4096 samples) knobs per insert
  - DRY/WET knob, with an attenuverter
- **Context menu**:
  - Insert chain latency, reported on the last line
