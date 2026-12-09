# SP4T Modules

The modules are grouped below by what they do to a signal: encode it into a
sound field, decode it back for monitoring or further patching, process it as a
whole, measure it, or work on it channel by channel. If most of your patching
so far has been in ordinary stereo, [Coming from ordinary
audio](../coming-from-ordinary-audio.md) maps the usual effects onto the
modules here.

```{admonition} Ambisonic signals carried over polyphonic cables
:class: note

Every jack labelled **AMB** carries a whole ambisonic signal over a polyphonic
cable with as many channels as the order it was encoded at (1st order = 4, 2nd
order = 9, 3rd order = 16).

Encoder modules have a switch control next to their **AMB** output to select
the ambisonic order.

The other modules auto-detect the order of the ambisonic signal(s) connected to
their **AMB** input(s) from the number of channels of the connected polyphonic
cable(s). If inputs of different orders are connected, the order of the
**AMB** output usually corresponds to the highest order found among the inputs
(lower-order inputs are aligned internally simply by adding silent ambisonic
channels and not by "upmixing" their signal).

Some decoder modules working with First-Order Ambisonics (FOA) may internally
truncate any order 2 or 3 signal that is passed to their **AMB** input, see
[below](FOA-decoders).
```

## Encoders

Modules that turn ordinary audio streams into a sound field.

- input: one or more regular audio channels
- output: an ambisonic signal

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

Modules that turn a sound field back into "directional" audio channels.

- input: an ambisonic signal
- output: one or more regular audio channels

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

The output audio channels are suited for direct playback or can be further
patched as desired. In the latter case, it is even possible to later re-encode
the processed channels into a new sound field, process it, decode it, and so
on...

(FOA-decoders)=
```{admonition} First-Order Ambisonics decoders
:class: note

The decoder modules in the table below may internally truncate a Higher-Order
Ambisonics (HOA) input signal into a First-Order Ambisonics (FOA) signal before
decoding it. Some of these modules may also ignore the Z (top-bottom axis) and
X (front-rear axis) FOA channels.

| Module | FOA vs. HOA treatment |
|---|---|
| [Stereo Out](stereo-out.md) | 1st order by default, or the W and Y channels alone (Mid/Side). Can decode HOA directly via its **decoding order** context menu. |
| [XY-MS Out](xy-ms-out.md) | the 1st-order horizontal channels only (W, X, Y), as the virtual microphones pick up no more than the 1st-order part of a field. |
| [UHJ Out](uhj-out.md) | the 1st-order horizontal channels only (W, X, Y), as defined by the UHJ format. |
| [Channels Out](channels-out.md) | depends on the layout: a horizontal ring takes 2N+1 channels for order N, a full-sphere layout (N+1)². A 3rd-order signal on a quad or stereo layout is truncated at 1st order. |

Usually, decoding a sound field to stereo doesn't require more than FOA, since a
pair of directional channels (virtual speakers or microphones) does not support
the resolution of the spatial information encoded in HOA. Two exceptions:

- [Stereo Out](stereo-out.md) can decode an input ambisonic signal at its
  original order, which for HOA signals typically results in sharp and
  unnatural sound field perception, interesting for some sound-design
  applications.
- [Ears Out](ears-out.md) always decodes at the order of its input, since
  headphones feed each ear separately and the extra detail of an HOA signal,
  height included, can then still be heard.
```

(HOA-decoders)=
```{admonition} Higher-Order Ambisonics decoders
:class: note

The decoder modules that support Higher-Order Ambisonics have to deal with how
narrower directional patterns (formed by decoding HOA-encoded sound fields)
affect the levels of the output decoded audio channels.

Output levels with respect to the order of the input ambisonic signal are
handled in one of two ways:

- **Preserve the level of the whole sound field.** [Stereo Out](stereo-out.md),
  [Ears Out](ears-out.md) and [Channels Out](channels-out.md) feed their output
  directional channels at the same overall level whatever the order of their
  input (at least by default), so raising the order of a patch does not change
  how loud it is. As a consequence, a source aimed straight at one of those
  directional channels does get *louder* as the order rises.
- **Preserve the level of a source.** [Beams Out](beams-out.md) does not
  compensate output channel gains. A source in the direction of a beam comes
  out at the level it went in, whatever the order and the pattern. A diffuse
  field gets *quieter* as the beams sharpen, just as it does on a real
  microphone with a narrower pattern.
```

## Processors

Modules that act on the sound field as a whole.

- input: an ambisonic signal
- output: the processed ambisonic signal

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

Modules that measure a sound field and return some diagnostics.

- input: an ambisonic signal
- output: a screen, CV, or both (and sometimes the ambisonic signal passed through)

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
(groups of) ambisonic channels independently of each other.

Some modules accept any polyphonic cable (not necessarily carrying an ambisonic
signal).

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
