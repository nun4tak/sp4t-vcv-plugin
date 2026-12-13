# Coming From Ordinary Audio

This page guides users who are already familiar with mono/stereo processing; it
helps them work out which of the [SP4T modules](modules/index.md) to choose for
processing a sound field encoded using [Ambisonics](ambisonics.md).

## Panning in three dimensions

One of the first use cases of Ambisonics, coming from ordinary audio, is panning
one or more sources. In stereo this is limited to placing each source towards
either the left or the right. In Ambisonics, sources can also be placed towards
the top or the bottom and towards the front or the rear, in all three
dimensions.

In VCV Rack this can be done using the SP4T [Stereo In](modules/stereo-in.md) or
[Source4 In](modules/source4-in.md) modules. The [Spin](modules/spin.md)
module, mapped to their angle parameters, or any ramp LFO patched to their angle
CV inputs, can make the sources spin around one or more axes.

Beyond moving single sources, a 3D sound field can be "panned" as a whole using
the [Rotate](modules/rotate.md) module.

Even when the sound field is decoded back as a stereo signal (e.g., using the
[Stereo Out](modules/stereo-out.md) module), moving the sources or the sound
field in three dimensions can result in rich and complex movements that are
more difficult to reproduce with conventional stereo panning modulation.

## From Mid/Side stereo to ambisonic effect chains

Ambisonics is the natural [3D extension to Mid/Side
encoding](Ambisonics-ms-encoding), and the whole ambisonic workflow illustrated
in {numref}`fig:wk` is very similar to a Mid/Side effect chain in stereo
processing. In VCV Rack, such a chain is built by patching one of the SP4T
[encoders](modules/index.md#encoders) to one or more
[processors](modules/index.md#processors) and finally to one of the
[decoders](modules/index.md#decoders) ({numref}`fig:chain`).

```{figure} images/ms_vs_ambisonic_chain.svg
:scale: 100 %
:name: fig:chain
:alt: a Mid/Side chain and an ambisonic chain, side by side
:class: custom-figure-spacing

An ambisonic effect chain (bottom) has the same shape as a Mid/Side chain
(top): encode, process, decode. Yellow arrows represent regular audio channels
and blue arrows ambisonic channels, which in Rack travel together on one
polyphonic cable.
```

Ambisonics can also be used as a stereo effect by placing a stereo decoder at
the end of the effect chain. Use one of [Stereo Out](modules/stereo-out.md) (a
pair of virtual speakers), [XY-MS Out](modules/xy-ms-out.md) (a pair of virtual
microphones), [Ears Out](modules/ears-out.md) (binaural, for headphones) or [UHJ
Out](modules/uhj-out.md) ("super stereo", rear side folded to the front side).
Each decodes in its own way; which one works best depends on the effect you
are after.

A stereo audio signal can be converted back and forth between Mid/Side (M/S) and
Left/Right (L/R) channels with no loss of audio quality. In Ambisonics, it is
also possible to convert between ambisonic (spherical harmonics) channels and
directional (ordinary audio) channels, using the [Channels
Out](modules/channels-out.md) and [Channels In](modules/channels-in.md) twin
modules ({numref}`fig:rt`). With the right settings (SAD decoder, a dense and regular channel
layout) the 3D spatial image goes through almost unchanged. In between, the
decoded directional channels can be patched like any other audio signal.

```{figure} images/channels_roundtrip.svg
:scale: 100 %
:name: fig:rt
:alt: the round trip from an ambisonic signal to directional channels and back
:class: custom-figure-spacing

The round trip through directional channels, with the same colour code as
{numref}`fig:chain`. Channels Out decodes the sound field to one channel per
direction of its layout; those are ordinary audio channels, which can go
through any module before Channels In encodes them back, using the same
layout.
```

First-Order Ambisonics (FOA) directly relates to Mid/Side stereo, so a 1st-order
ambisonic signal with four channels (W, Y, Z, X in AmbiX format) can be treated
almost as freely as the mid and side channels of a stereo signal. Higher-Order
Ambisonics (HOA) cannot: its channels are more interdependent, and the
higher-order ones encode complex spatial patterns across multiple dimensions, so
treating them on their own ruins the spatial image of the encoded sound field.
Most SP4T [processing](modules/index.md#processors) and
[utility](modules/index.md#utilities) modules treat both FOA and HOA channels
together in a consistent way; those that act on single channels, like
[Gain](modules/gain.md) and [Mute](modules/mute.md), are there for
experimentation.

The first ambisonic channel (W) is a special case: as it is omni-directional,
it can always be treated freely without affecting the encoded spatial
directions ([Split Insert](modules/split-insert.md) has one effect loop for it
and another for all the other channels, FOA or HOA).

## Audio frequencies vs. sound field directions

Most of what the SP4T modules do with Ambisonics has a counterpart in ordinary
audio processing. Both have similar mathematical representations ([harmonic
expansion](Ambisonics-order)) and it is easy to find analogies between *acting
on the directions of an ambisonic signal* and *acting on the frequencies of a
regular audio signal*.

There is indeed a parallel between the "low" vs. "high" frequencies of an audio
signal and the "broad" vs. "fine" spatial details of an ambisonic signal (i.e.,
the "low" vs. "high" order ambisonic channels), as shown in
{numref}`fig:order`.

```{figure} images/frequency_vs_order.svg
:scale: 100 %
:name: fig:order
:alt: the same roll-off applied to frequencies and to ambisonic orders
:class: custom-figure-spacing

The same roll-off on two different axes. Applied to the frequencies of an audio
signal it is a low-pass filter (left); applied to the orders of an ambisonic
signal it blurs the spatial detail of the sound field (right, what
[Blur Sharp](modules/blur-sharp.md) does). Mirrored, it is a high-pass filter
on one side and spatial sharpening on the other.
```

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
| an auto-panner | modulating the blend between the field and its mirror | [Flip](modules/flip.md) |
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
