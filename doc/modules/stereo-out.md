# SP4T Stereo Out

```{image} ../images/modules_exported/SP4T-Stereo-Out.png
:alt: SP4T Stereo Out
:class: module-panel
```

*Decodes the sound field to a pair of stereo speakers.*

The two virtual speakers are positioned in front of the listener, in the
horizontal plane. **SPREAD** corresponds to the angle between each speaker and
the X (front-rear) axis: 0° makes both outputs the same (mono), 90° is hard
left/right.

This is a basic decoder that is very cheap on CPU. Although it captures the
whole 3D sound field poorly, it may still be interesting for some sound design
experiments. For headphones, you may want to use the
[Ears Out](ears-out.md) module instead (binaural decoding, more
CPU-hungry).

**Decoding order**, in the right-click menu, says how much of the input the two
virtual speakers are fed from:

- **Auto**: the order of the input, whatever it carries. See below — it is
  the striking one, not the sensible one.
- **1st** (the default): what a pair of speakers can really carry, which is
  how [Channels Out](channels-out.md) treats a two-speaker layout.
- **1st (Mid/Side)**: cheaper still and less accurate, reading the W and Y
  channels alone and ignoring the rest. This is what earlier versions called
  "crude mode". The two options below do not apply to it.

On **Auto**, and unlike every other decoder here, the module decodes a
higher-order input at its own order instead of clamping it to what a pair of
speakers can carry. Each virtual speaker is then fed from a narrower slice of
the field as the order rises, and the panning sharpens with it: at **SPREAD** 30°, a source 30° off centre
comes out 3 dB louder on one side than the other with a 1st-order input, and
19 dB with a 3rd-order one. That is well beyond what two speakers can really
render — a hard, vivid panning effect the other stereo decoders cannot give
you, and an odd one: past the speaker direction the panning comes *back*. At
3rd order and **SPREAD** 30° the separation peaks around 45° off centre and
falls again towards the sides, where the narrow pattern feeding each speaker
has side lobes, so a source swinging past the side seems to pull back towards
the middle.
Worth reaching for deliberately, which is why it is not the default.

**Max-rE weighting**, in the menu and on by default, tapers the higher orders
of the decoding; it is the same option as on
[Channels Out](channels-out.md) and [Ears Out](ears-out.md). Turning it
off narrows what each virtual speaker is fed from — 22.6 dB of separation at 30° off centre
instead of 19.1 at 3rd order — but the side and rear lobes grow with it, and a
source behind and to the left then comes out louder on the *right*. That is
what the weighting is there to tame.

**Diffuse-field level compensation**, also in the menu and on by default, keeps
the overall level of the output the same whatever the order of the input. Left
off, a 3rd-order field comes out about 5.5 dB quieter than the same field at
1st order, because the narrower patterns gather less of it. With it on,
it is instead a source sitting at a speaker direction that gets louder as the
order rises — the same trade the other decoders of the plugin make. A
1st-order input sounds the same either way, and so does switching the max-rE
weighting: with compensation on, only the image changes, not the level.

## Technical specifications

- **Width**: 4 HP
- **Inputs**:
  - AMB
  - CV: SPREAD (unipolar)
- **Outputs**:
  - L, R
- **Parameters**:
  - SPREAD (0–90°, default 45°) knob, with a trim
- **Context menu**:
  - Decoding order (`auto`, `1st` — the default, `1st Mid/Side`)
  - Max-rE weighting (on by default)
  - Diffuse-field level compensation (on by default)
