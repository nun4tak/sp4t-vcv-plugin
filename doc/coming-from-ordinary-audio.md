# Coming From Ordinary Audio

This page guides users who are already familiar with mono/stereo processing; it
helps them work out which SP4T module to choose for processing a sound field.

## Audio frequencies vs. sound field directions

Most of what the [SP4T modules](modules/index.md) do with
[Ambisonics](ambisonics.md) has a counterpart in ordinary audio processing. Both
have similar mathematical representations (harmonic expansion) and it is easy to
find analogies between *acting on the directions of an ambisonic signal* and
*acting on the frequencies of a regular audio signal*. There is indeed a
parallel between the "low" vs. "high" frequencies of an audio signal and the
"broad" vs. "fine" spatial details of an ambisonic signal (i.e., the "low" vs.
"high" order ambisonic channels).

## Mid/Side vs. ambisonic effect chains

There is also an easy parallel between the whole ambisonic workflow illustrated
in {ref}`this figure <fig:wk>` and a Mid/Side effect chain in stereo processing.
In Ambisonics, such a chain is achieved by patching one of the SP4T
[encoders](modules/index.md#encoders) to one or more
[processors](modules/index.md#processors) and finally to one of the
[decoders](modules/index.md#decoders).

## Which module for which operation

The table below compares typical operations on mono/stereo signals with their
counterpart operation in Ambisonics, together with the corresponding SP4T
modules.

| Mono/Stereo | Ambisonics | SP4T Module(s) |
|---|---|---|
| panning a source | encoding a source at an azimuth and an elevation | [Stereo In](modules/stereo-in.md), [Source4 In](modules/source4-in.md) |
| a low-pass filter | spatial blurring: keep low order channels and roll the high order ones off | [Blur Sharp](modules/blur-sharp.md) |
| a high-pass filter | spatial sharpening: attenuate low order channels and keep the high order ones | [Blur Sharp](modules/blur-sharp.md) |
| a stereo width control | controlling the balance of low order channels vs. the high order ones | [Blur Sharp](modules/blur-sharp.md) |
| M/S processing | sending the omni-directional part and the directional part through separate effects | [Split Insert](modules/split-insert.md) |
| stereo balance | rotating the sound field | [Rotate](modules/rotate.md) |
| swapping L/R channels | mirroring the field across an axis | [Flip](modules/flip.md) |
| a chorus effect | decorrelating the channels | [Smear](modules/smear.md) |
| a mixer | summing two or more sound fields | [Mix3](modules/mix3.md) |
| a crossfader | fading one whole sound field into another | [XFade](modules/xfade.md) |
| a band-pass filter | keeping the sound that arrives from one direction and attenuating the rest | [Focus](modules/focus.md) |
| a band-reject filter, or a notch | removing the sound that arrives from one direction and keeping the rest | [Focus](modules/focus.md) |
| a filter bank | a bank of beams (virtual microphones), one output per direction | [Beams Out](modules/beams-out.md), [Channels Out](modules/channels-out.md) (SAD decoder) |
| a multi-band effect chain | decoding an ambisonic signal into directional channels, processing them as regular audio channels and re-encoding them back into an ambisonic signal | [Channels Out](modules/channels-out.md) (SAD decoder), [Channels In](modules/channels-in.md) |
| a spectrum analyser | monitoring signal energy by direction (instead of by frequency) | [Power Map](modules/power-map.md) |
| an envelope follower | following where the field has maximum energy, with slew | [Follow](modules/follow.md) |
| a pitch tracker | tracking the direction of maximum energy in a sound field | [Follow](modules/follow.md) |
| a side-chain detector | measuring how much sound arrives from one chosen direction, as a gate or an envelope | [Probe](modules/probe.md) |
