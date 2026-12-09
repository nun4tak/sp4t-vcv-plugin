# Coming from ordinary audio

Most of what these modules do has a counterpart in ordinary audio processing,
and one idea covers most of it: **the ambisonic order plays the part that
frequency plays in a filter**. The omnidirectional W channel is the DC of a
sound field — the same from every direction — the three 1st-order channels
are its fundamental, and every order above that adds finer detail. So
"low" and "high" below mean low and high *spatial* frequency, and have nothing
to do with the pitch of the sound.

| If you know | In ambisonics it is | Input | Output | Module |
|---|---|---|---|---|
| a pan pot | encoding a source at an azimuth and an elevation | audio | sound field | [Stereo In](modules/stereo-in.md), [Source4 In](modules/source4-in.md) |
| a low-pass filter | spatial blur: keep W and the low orders, roll the high ones off, and sources widen | sound field | sound field | [Blur Sharp](modules/blur-sharp.md) |
| a high-pass filter | spatial sharpen: attenuate W, keep the directional orders, and the image narrows | sound field | sound field | [Blur Sharp](modules/blur-sharp.md) |
| a stereo width control | the same control described the other way round: the balance of W against the directional part, which is what M/S width is | sound field | sound field | [Blur Sharp](modules/blur-sharp.md) |
| M/S processing | sending the omni part and the directional part through separate effects | sound field | sound field | [Split Insert](modules/split-insert.md) |
| balance, or rotating a stereo image | yaw; pitch and roll have no stereo equivalent | sound field | sound field | [Rotate](modules/rotate.md) |
| swapping two channels | mirroring the field across an axis | sound field | sound field | [Flip](modules/flip.md) |
| chorus, or a diffuser | decorrelating the channels | sound field | sound field | [Smear](modules/smear.md) |
| a crossfader | fading one whole sound field into another | sound field | sound field | [XFade](modules/xfade.md) |
| a band-pass filter | keeping the sound that arrives from one direction and attenuating the rest | sound field | sound field | [Focus](modules/focus.md) |
| a band-reject filter, or a notch | removing the sound that arrives from one direction and keeping the rest | sound field | sound field | [Focus](modules/focus.md) |
| a crossover, or a filter bank | a bank of beams, one output per direction | sound field | audio | [Beams Out](modules/beams-out.md) |
| a spectrum analyser | energy by direction instead of by frequency | sound field | screen | [Power Map](modules/power-map.md) |
| an envelope follower | how directional the field is, i.e. **D/T** | sound field | CV | [Follow](modules/follow.md) |
| a pitch tracker | where the sound comes from, held through silence while **D/T** says whether to trust it | sound field | CV | [Follow](modules/follow.md) |
| a side-chain detector | how much sound arrives from one chosen direction, as a gate or an envelope | sound field | CV | [Probe](modules/probe.md) |

Where the analogies break down:

- **The spatial filters change nothing about the audio spectrum.** Blurring
  does not make a sound darker; it makes it wider.
- **There are no steep slopes.** Frequency runs for ten octaves, the order
  only reaches 3 here, so a spatial filter has about four "octaves" to work
  in and every one of them is gentle. Two sources closer together than the
  order can resolve blur into one, the way two tones inside one analysis bin
  do.
- **A beam leaves the ambisonic domain.** What comes out of
  [Beams Out](modules/beams-out.md) is plain audio, which can no longer be rotated
  or decoded — unlike the spatial filters above, which hand back a sound
  field.
- **[Gain](modules/gain.md), [Mute](modules/mute.md), [Split](modules/split.md) and
  [Merge](modules/merge.md) are not a mixer.** They look like one, but their
  channels are spherical harmonics, not sources. Turning one down does not
  turn a sound down: it reshapes the whole field, every source in it at once.
  The module that mixes sound fields the way a mixer mixes tracks is
  [Mix3](modules/mix3.md).
