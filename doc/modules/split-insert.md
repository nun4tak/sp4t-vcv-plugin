# SP4T Split Insert

```{image} ../images/modules_exported/SP4T-Split-Insert.png
:alt: SP4T Split Insert
:class: module-panel
```

*Two effect inserts, one for the omni part of the field and one for the rest.*

The input **AMB** signal is split into two paths:

- the omni-directional channel (1st one) goes through the top send and
  return (monophonic cables)
- the directional channels (all the other ones) go through the bottom send and
  return (polyphonic cables)

Patch an effect into either path to process one without touching the other
(e.g., reverb on the omni part only). Each send is normalled to its return.

The two are merged back and are mixed with the input **AMB** signal according to
**DRY/WET** (linear crossfade) before going through the output **AMB**.

Each path has a pre and post insert gain, as well as a delay compensation in
samples: set it to the latency of the effect inserted in that path so the dry
signal and the other path are held back to match. With nothing patched into the
return, that same knob turns the path into a plain delay of as many samples.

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
