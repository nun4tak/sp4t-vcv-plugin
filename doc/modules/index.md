# SP4T Modules

The modules are grouped by what they do to a signal: encode it into a sound
field, decode it back for listening, process it as a whole, measure it, or
work on it channel by channel. Each has its own page; the cards below and the
menu on the left list them all.

Every jack labelled **AMB** carries a whole ambisonic signal over a polyphonic
cable with as many channels as the order it was encoded at (1st order = 4, 2nd
order = 9, 3rd order = 16).

## Encoders

Modules that turn ordinary audio streams into a sound field (input: one or more
regular audio channels --- output: an ambisonic signal).

```{container} module-cards

- ![SP4T Stereo In](../images/modules_exported/thumbs/SP4T-Stereo-In.png)
  [**Stereo In**](stereo-in.md)  
  Ambisonic encoder for one panned mono or stereo source.
- ![SP4T Source4 In](../images/modules_exported/thumbs/SP4T-Source4-In.png)
  [**Source4 In**](source4-in.md)  
  Ambisonic encoder for up to four point sources, or 64 with polyphonic cables.
- ![SP4T Channels In](../images/modules_exported/thumbs/SP4T-Channels-In.png)
  [**Channels In**](channels-in.md)  
  Encodes up to 16 channels of a layout into one ambisonic sound field.

```

```{toctree}
:hidden:

stereo-in
source4-in
channels-in
```

## Decoders

Modules that turn an sound field back into something we can listen to (input: an
ambisonic signal --- output: one or more regular audio channels suitable for
playback).

**Levels and the ambisonic order.** Encoding a patch at a higher order should
not change how loud it is. [Stereo Out](stereo-out.md),
[Ears Out](ears-out.md) and [Channels Out](channels-out.md) therefore
come out at the same overall level whatever the order of their input, give or
take a decibel. What moves instead is a single source aimed straight at a
speaker: it gets *louder* as the order rises and the decoding sharpens around
it. That is the trade, and it is the same one every decoder here makes.

[Beams Out](beams-out.md) deliberately does the opposite. Its outputs are
virtual microphones rather than speaker feeds, and a sharper microphone really
does pick up less of a diffuse field, so what stays put there is the level of a
source on the beam. [XY-MS Out](xy-ms-out.md) and [UHJ Out](uhj-out.md)
read 1st order only, so the question does not arise for them — the
**Diffuse-field level compensation** in XY-MS Out's menu is about its pattern
and spread, not about the order. Stereo Out has a switch of the same name,
which does concern the order and is on by default.

```{container} module-cards

- ![SP4T Stereo Out](../images/modules_exported/thumbs/SP4T-Stereo-Out.png)
  [**Stereo Out**](stereo-out.md)  
  Decodes the sound field to a pair of stereo speakers.
- ![SP4T Ears Out](../images/modules_exported/thumbs/SP4T-Ears-Out.png)
  [**Ears Out**](ears-out.md)  
  Decodes the sound field to headphones (binaural).
- ![SP4T XY-MS Out](../images/modules_exported/thumbs/SP4T-XY-MS-Out.png)
  [**XY-MS Out**](xy-ms-out.md)  
  Decodes the sound field to stereo with a pair of virtual coincident microphones (X/Y or M/S).
- ![SP4T UHJ Out](../images/modules_exported/thumbs/SP4T-Uhj-Out.png)
  [**UHJ Out**](uhj-out.md)  
  Decodes the sound field to two-channel UHJ stereo.
- ![SP4T Channels Out](../images/modules_exported/thumbs/SP4T-Channels-Out.png)
  [**Channels Out**](channels-out.md)  
  Decodes the sound field to a layout of up to 16 output channels.
- ![SP4T Beams Out](../images/modules_exported/thumbs/SP4T-Beams-Out.png)
  [**Beams Out**](beams-out.md)  
  Decodes the sound field with up to 16 virtual microphones pointed in arbitrary directions.

```

```{toctree}
:hidden:

stereo-out
ears-out
xy-ms-out
uhj-out
channels-out
beams-out
```

## Processors

Modules that act on the sound field as a whole (input: an ambisonic signal ---
output: the processed ambisonic signal).

```{container} module-cards

- ![SP4T Rotate](../images/modules_exported/thumbs/SP4T-Rotate.png)
  [**Rotate**](rotate.md)  
  Rotates the whole sound field.
- ![SP4T Flip](../images/modules_exported/thumbs/SP4T-Flip.png)
  [**Flip**](flip.md)  
  Mirrors the sound field across one or more axes.
- ![SP4T Blur Sharp](../images/modules_exported/thumbs/SP4T-Blur-Sharp.png)
  [**Blur Sharp**](blur-sharp.md)  
  Blurs or sharpens the sound field.
- ![SP4T Focus](../images/modules_exported/thumbs/SP4T-Focus.png)
  [**Focus**](focus.md)  
  Keeps or removes the sound that arrives from one direction.

```

```{toctree}
:hidden:

rotate
flip
blur-sharp
focus
```

## Analyzers

Modules that measure a sound field and report what they find rather than
changing it (input: an ambisonic signal --- output: a screen, CV, or both).
Power Map passes its input on unchanged, so it can sit in line with the
signal it watches; Follow and Probe only listen.

```{container} module-cards

- ![SP4T Power Map](../images/modules_exported/thumbs/SP4T-Power-Map.png)
  [**Power Map**](power-map.md)  
  A map of where the sound comes from.
- ![SP4T Follow](../images/modules_exported/thumbs/SP4T-Follow.png)
  [**Follow**](follow.md)  
  Tracks the Direction of Arrival (DoA) of a source in the sound field.
- ![SP4T Probe](../images/modules_exported/thumbs/SP4T-Probe.png)
  [**Probe**](probe.md)  
  Analyses how much energy of the sound field is concentrated around a given direction.

```

```{toctree}
:hidden:

power-map
follow
probe
```

## Utilities

Utility modules to mix whole sound fields, and to split, merge or process
(groups of) ambisonic channels independently of each other. Some modules
accept any polyphonic cable (not necessarily carrying an ambisonic signal).
One of them carries no signal at all: Spin turns the angles of the others.

```{container} module-cards

- ![SP4T Mix3](../images/modules_exported/thumbs/SP4T-Mix3.png)
  [**Mix3**](mix3.md)  
  Ambisonic mixer for up to three input signals.
- ![SP4T XFade](../images/modules_exported/thumbs/SP4T-XFade.png)
  [**XFade**](xfade.md)  
  Crossfades between two sound fields.
- ![SP4T Gain](../images/modules_exported/thumbs/SP4T-Gain.png)
  [**Gain**](gain.md)  
  A gain per ambisonic channel.
- ![SP4T Mute](../images/modules_exported/thumbs/SP4T-Mute.png)
  [**Mute**](mute.md)  
  A mute per ambisonic channel.
- ![SP4T Split Insert](../images/modules_exported/thumbs/SP4T-Split-Insert.png)
  [**Split Insert**](split-insert.md)  
  Two effect inserts, one for the omni part of the field and one for the rest.
- ![SP4T Split](../images/modules_exported/thumbs/SP4T-Split.png)
  [**Split**](split.md)  
  Splits an ambisonic signal into its separate channels.
- ![SP4T Merge](../images/modules_exported/thumbs/SP4T-Merge.png)
  [**Merge**](merge.md)  
  Builds an ambisonic signal from separate channels.
- ![SP4T Smear](../images/modules_exported/thumbs/SP4T-Smear.png)
  [**Smear**](smear.md)  
  Decorrelates the channels of a polyphonic signal.
- ![SP4T Spin](../images/modules_exported/thumbs/SP4T-Spin.png)
  [**Spin**](spin.md)  
  Spins the angles of the other modules.
- ![SP4T Blank](../images/modules_exported/thumbs/SP4T-Blank.png)
  [**Blank**](blank.md)  
  Fills a gap in the rack.

```

```{toctree}
:hidden:

mix3
xfade
gain
mute
split-insert
split
merge
smear
spin
blank
```

## Coming from ordinary audio

Most of what these modules do has a counterpart in ordinary audio processing,
and one idea covers most of it: **the ambisonic order plays the part that
frequency plays in a filter**. The omnidirectional W channel is the DC of a
sound field — the same from every direction — the three 1st-order channels
are its fundamental, and every order above that adds finer detail. So
"low" and "high" below mean low and high *spatial* frequency, and have nothing
to do with the pitch of the sound.

| If you know | In ambisonics it is | Input | Output | Module |
|---|---|---|---|---|
| a pan pot | encoding a source at an azimuth and an elevation | audio | sound field | [Stereo In](stereo-in.md), [Source4 In](source4-in.md) |
| a low-pass filter | spatial blur: keep W and the low orders, roll the high ones off, and sources widen | sound field | sound field | [Blur Sharp](blur-sharp.md) |
| a high-pass filter | spatial sharpen: attenuate W, keep the directional orders, and the image narrows | sound field | sound field | [Blur Sharp](blur-sharp.md) |
| a stereo width control | the same control described the other way round: the balance of W against the directional part, which is what M/S width is | sound field | sound field | [Blur Sharp](blur-sharp.md) |
| M/S processing | sending the omni part and the directional part through separate effects | sound field | sound field | [Split Insert](split-insert.md) |
| balance, or rotating a stereo image | yaw; pitch and roll have no stereo equivalent | sound field | sound field | [Rotate](rotate.md) |
| swapping two channels | mirroring the field across an axis | sound field | sound field | [Flip](flip.md) |
| chorus, or a diffuser | decorrelating the channels | sound field | sound field | [Smear](smear.md) |
| a crossfader | fading one whole sound field into another | sound field | sound field | [XFade](xfade.md) |
| a band-pass filter | keeping the sound that arrives from one direction and attenuating the rest | sound field | sound field | [Focus](focus.md) |
| a band-reject filter, or a notch | removing the sound that arrives from one direction and keeping the rest | sound field | sound field | [Focus](focus.md) |
| a crossover, or a filter bank | a bank of beams, one output per direction | sound field | audio | [Beams Out](beams-out.md) |
| a spectrum analyser | energy by direction instead of by frequency | sound field | screen | [Power Map](power-map.md) |
| an envelope follower | how directional the field is, i.e. **D/T** | sound field | CV | [Follow](follow.md) |
| a pitch tracker | where the sound comes from, held through silence while **D/T** says whether to trust it | sound field | CV | [Follow](follow.md) |
| a side-chain detector | how much sound arrives from one chosen direction, as a gate or an envelope | sound field | CV | [Probe](probe.md) |

Where the analogies break down:

- **The spatial filters change nothing about the audio spectrum.** Blurring
  does not make a sound darker; it makes it wider.
- **There are no steep slopes.** Frequency runs for ten octaves, the order
  only reaches 3 here, so a spatial filter has about four "octaves" to work
  in and every one of them is gentle. Two sources closer together than the
  order can resolve blur into one, the way two tones inside one analysis bin
  do.
- **A beam leaves the ambisonic domain.** What comes out of
  [Beams Out](beams-out.md) is plain audio, which can no longer be rotated
  or decoded — unlike the spatial filters above, which hand back a sound
  field.
- **[Gain](gain.md), [Mute](mute.md), [Split](split.md) and
  [Merge](merge.md) are not a mixer.** They look like one, but their
  channels are spherical harmonics, not sources. Turning one down does not
  turn a sound down: it reshapes the whole field, every source in it at once.
  The module that mixes sound fields the way a mixer mixes tracks is
  [Mix3](mix3.md).

### Modules that use only part of the sound field

Most modules read every channel of the input and work in all three
dimensions. These do not, which matters when a scene loses its height or its
detail on the way through:

| Module | What it uses |
|---|---|
| [Stereo Out](stereo-out.md) | 1st order by default, as a pair of speakers carries no more, or the W and Y channels alone (Mid/Side). Its **decoding order** menu also offers **Auto**, which decodes at the order of the input and which no other decoder here does with two outputs. Both virtual speakers lie in the horizontal plane in front of the listener, so a source above or below is heard but its height is not |
| [XY-MS Out](xy-ms-out.md) | the 1st-order horizontal channels only (W, X, Y). That is exact rather than a shortcut: a 1st-order microphone picks up no more than the 1st-order part of a field |
| [UHJ Out](uhj-out.md) | the 1st-order horizontal channels only; height and everything above 1st order are dropped, since the UHJ format has no room for them |
| [Channels Out](channels-out.md) | as much of the signal as the layout can carry: a horizontal ring takes 2N+1 channels for order N, a full-sphere layout (N+1)². A 3rd-order signal on a quad is decoded at 1st order and the other channels go unused |
| [Channels In](channels-in.md), [Source4 In](source4-in.md), [Stereo In](stereo-in.md) | the encoding order is the switch on the panel, 1st to 3rd, not the highest available: a layout or a source encoded at 1st order throws its detail away before anything downstream sees it |

Three more depend on the order in use rather than on the module:

- [Power Map](power-map.md), [Follow](follow.md) and
  [Probe](probe.md) analyse at the order of the input by default, and the
  menu can take them lower: at 1st order a map is blurry, the follower reports
  the average direction of the whole field rather than the loudest part of it,
  and the probe analysis is done equally on the whole field.
- [Blur Sharp](blur-sharp.md) has nothing to work with on a 1st-order
  input beyond W against the three directional channels, so its **SLOPE**
  control does nothing there.
- [Focus](focus.md) points one beam at a direction, and its **ORDER**
  cannot make that beam sharper than the input allows: a 1st-order input gives
  a wide beam and, in **CUT**, a wide hole.
