# SP4T Modules

The modules are grouped by what they do to a signal: encode it into a sound
field, decode it back for listening, process it as a whole, or work on it
channel by channel.

Every jack labelled **AMB** carries a whole ambisonic signal over a polyphonic
cable with as many channels as the order it was encoded at (1st order = 4, 2nd
order = 9, 3rd order = 16).

```{warning}

This page still needs some work! (draft document)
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
| a pan pot | encoding a source at an azimuth and an elevation | audio | sound field | [Stereo In](#sp4t-stereo-in), [Source4 In](#sp4t-source4-in) |
| a low-pass filter | spatial blur: keep W and the low orders, roll the high ones off, and sources widen | sound field | sound field | [Blur Sharp](#sp4t-blur-sharp) |
| a high-pass filter | spatial sharpen: attenuate W, keep the directional orders, and the image narrows | sound field | sound field | [Blur Sharp](#sp4t-blur-sharp) |
| a stereo width control | the same control described the other way round: the balance of W against the directional part, which is what M/S width is | sound field | sound field | [Blur Sharp](#sp4t-blur-sharp) |
| M/S processing | sending the omni part and the directional part through separate effects | sound field | sound field | [Split Insert](#sp4t-split-insert) |
| balance, or rotating a stereo image | yaw; pitch and roll have no stereo equivalent | sound field | sound field | [Rotate](#sp4t-rotate) |
| swapping two channels | mirroring the field across an axis | sound field | sound field | [Flip](#sp4t-flip) |
| chorus, or a diffuser | decorrelating the channels | sound field | sound field | [Smear](#sp4t-smear) |
| a crossfader | fading one whole sound field into another | sound field | sound field | [XFade](#sp4t-xfade) |
| a band-pass filter | keeping the sound that arrives from one direction and attenuating the rest | sound field | sound field | [Focus](#sp4t-focus) |
| a band-reject filter, or a notch | removing the sound that arrives from one direction and keeping the rest | sound field | sound field | [Focus](#sp4t-focus) |
| a crossover, or a filter bank | a bank of beams, one output per direction | sound field | audio | [Beams Out](#sp4t-beams-out) |
| a spectrum analyser | energy by direction instead of by frequency | sound field | screen | [Power Map](#sp4t-power-map) |
| an envelope follower | how directional the field is, i.e. **D/T** | sound field | CV | [Follow](#sp4t-follow) |
| a pitch tracker | where the sound comes from, held through silence while **D/T** says whether to trust it | sound field | CV | [Follow](#sp4t-follow) |
| a side-chain detector | how much sound arrives from one chosen direction, as a gate or an envelope | sound field | CV | [Probe](#sp4t-probe) |

Where the analogies break down:

- **The spatial filters change nothing about the audio spectrum.** Blurring
  does not make a sound darker; it makes it wider.
- **There are no steep slopes.** Frequency runs for ten octaves, the order
  only reaches 3 here, so a spatial filter has about four "octaves" to work
  in and every one of them is gentle. Two sources closer together than the
  order can resolve blur into one, the way two tones inside one analysis bin
  do.
- **A beam leaves the ambisonic domain.** What comes out of
  [Beams Out](#sp4t-beams-out) is plain audio, which can no longer be rotated
  or decoded — unlike the spatial filters above, which hand back a sound
  field.
- **[Gain](#sp4t-gain), [Mute](#sp4t-mute), [Split](#sp4t-split) and
  [Merge](#sp4t-merge) are not a mixer.** They look like one, but their
  channels are spherical harmonics, not sources. Turning one down does not
  turn a sound down: it reshapes the whole field, every source in it at once.
  The module that mixes sound fields the way a mixer mixes tracks is
  [Mix3](#sp4t-mix3).

### Modules that use only part of the sound field

Most modules read every channel of the input and work in all three
dimensions. These do not, which matters when a scene loses its height or its
detail on the way through:

| Module | What it uses |
|---|---|
| [Stereo Out](#sp4t-stereo-out) | 1st order by default, as a pair of speakers carries no more, or the W and Y channels alone (Mid/Side). Its **decoding order** menu also offers **Auto**, which decodes at the order of the input and which no other decoder here does with two outputs. Both virtual speakers lie in the horizontal plane in front of the listener, so a source above or below is heard but its height is not |
| [XY-MS Out](#sp4t-xy-ms-out) | the 1st-order horizontal channels only (W, X, Y). That is exact rather than a shortcut: a 1st-order microphone picks up no more than the 1st-order part of a field |
| [UHJ Out](#sp4t-uhj-out) | the 1st-order horizontal channels only; height and everything above 1st order are dropped, since the UHJ format has no room for them |
| [Channels Out](#sp4t-channels-out) | as much of the signal as the layout can carry: a horizontal ring takes 2N+1 channels for order N, a full-sphere layout (N+1)². A 3rd-order signal on a quad is decoded at 1st order and the other channels go unused |
| [Channels In](#sp4t-channels-in), [Source4 In](#sp4t-source4-in), [Stereo In](#sp4t-stereo-in) | the encoding order is the switch on the panel, 1st to 3rd, not the highest available: a layout or a source encoded at 1st order throws its detail away before anything downstream sees it |

Three more depend on the order in use rather than on the module:

- [Power Map](#sp4t-power-map), [Follow](#sp4t-follow) and
  [Probe](#sp4t-probe) analyse at the order of the input by default, and the
  menu can take them lower: at 1st order a map is blurry, the follower reports
  the average direction of the whole field rather than the loudest part of it,
  and the probe analysis is done equally on the whole field.
- [Blur Sharp](#sp4t-blur-sharp) has nothing to work with on a 1st-order
  input beyond W against the three directional channels, so its **SLOPE**
  control does nothing there.
- [Focus](#sp4t-focus) points one beam at a direction, and its **ORDER**
  cannot make that beam sharper than the input allows: a 1st-order input gives
  a wide beam and, in **CUT**, a wide hole.

## Encoders

Modules that turn ordinary audio streams into a sound field (input: one or more
regular audio channels --- output: an ambisonic signal).

### SP4T Stereo In

```{image} images/modules/SP4TStereoIn.svg
:alt: SP4T Stereo In
:class: module-panel
```

*Ambisonic encoder for one panned mono or stereo source.*

Places either a mono point source or a pair of L/R stereo point sources in 3D
space with the **AZ** (azimuth) and **ELEV** (elevation) knobs. The source is
mono when only the left input is patched, and stereo when both are. In the
latter case, **SPREAD** sets the angle between each of the two L/R sources and
the "mono" direction that the knobs point at.

The switch next to the **AMB** output selects the order (1, 2, 3) of the encoded
ambisonic signal. Increasing the order encodes the sound field at a higher
spatial resolution, which results in more channels (4, 9, 16) carried by the
output polyphonic cable.

The switch below the **AZ** knob flips the sign of the azimuth angle for both
the knob and input CV: `+` follows the ambisonic convention (a
positive angle turns the source to the left) while `-` may be more intuitive
(turning the knob right moves the source to the right).

The screen shows the position(s) — direction(s) — of the source(s).
Different view modes are available via the right-click menu, which also sizes
the source labels: 60, 80, 100 or 120% of their standard size.

- **Width**: 10 HP
- **In**: L (mono), R — **Out**: AMB
- **Knobs**: AZ (±180°), ELEV (±90°), SPREAD (0–90°, default 45°), each with a
  CV input and a trim

### SP4T Source4 In

```{image} images/modules/SP4TSource4In.svg
:alt: SP4T Source4 In
:class: module-panel
```

*Ambisonic encoder for up to four point sources, or 64 with polyphonic cables.*

One column per source (input at the bottom), each with its own **AZ** and
**ELEV** knobs and CV inputs. In addition, the **OMNI** input can be used to add
an omni-directional source (sound coming from everywhere in 3D space).

A source input also takes a polyphonic cable (up to 16 sources per column, 64 in
total). The **AZ** and **ELEV** CV inputs are read channel per channel, so a
polyphonic CV spreads the channels of a column over as many directions, while a
monophonic one — or the knob on its own — sends them all to the same place.
Channels past the end of a shorter CV stay on the knob direction.

Each CV row is normalled from left to right: a jack with nothing patched takes
the signal of the nearest patched jack on its left.

The switch next to the **AMB** output selects the order (1, 2, 3) of the encoded
ambisonic signal. Increasing the order encodes the sound field at a higher
spatial resolution, which results in more channels (4, 9, 16) carried by the
output polyphonic cable.

The sign of the azimuth angle can be flipped for both the knobs and input CVs
via the right-click menu: the default sign follows the ambisonic convention (a
positive angle turns the source to the left) while the flipped sign may be more
intuitive (turning the knob right moves the source to the right).

The screen shows the positions — directions — of the sources being encoded,
labelled with the number of the input they come from. A source carried by a
polyphonic cable also has its channel in the label: `3|2` is the second channel
of input 3. Different view modes are available via the right-click menu,
which also scales the source labels.

- **Width**: 10 HP
- **In**: 4 sources (polyphonic, up to 16 channels each), OMNI — **Out**: AMB
- **Knobs**: AZ (±180°) and ELEV (±90°) per source, each with a CV input

### SP4T Channels In

```{image} images/modules/SP4TChannelsIn.svg
:alt: SP4T Channels In
:class: module-panel
```

*Encodes up to 16 channels of a layout into one ambisonic sound field.*

The counterpart of [Channels Out](#sp4t-channels-out), and its mirror image on
the panel: 16 input jacks down the left, numbered 1 to 16, and the ambisonic
output at the bottom right. Each channel is given a direction, and the module
encodes whatever arrives on it as a source coming from there — so a surround
mix, a set of microphone feeds or any bundle of channels whose directions you
know becomes a sound field you can rotate, process and decode again.

The **POLY** input takes all the channels on one cable. A channel reads its own
jack when something is patched into it and falls back to the matching channel
of the polyphonic cable otherwise, so the two can be mixed freely — patch
POLY for the bulk and override single channels as needed.

The layout is the same table, with the same presets, as Channels Out: **LAYOUT**
and its buttons step through them, **PAGE** turns the four rows of the table,
and each row holds the channel's **AZ**, **ELEV** and **LFE**. The rules for
editing it are described [there](#sp4t-channels-out) and are identical here, as
are the screen options of the right-click menu; the 3D screen shows where each
channel is taken to be, rather than where it is sent.

The switch next to the output selects the order (1, 2, 3) of the encoded
signal, as on [Source4 In](#sp4t-source4-in): a higher order carries the
layout more sharply and costs more channels on the cable (4, 9, 16). Note that
it does not default to the highest — a 7.1.4 layout encoded at 1st order
throws most of its detail away, so set it to suit.

An LFE channel has no direction to be encoded from. By default it is **added
to the omni (W) channel**, which is where a non-directional signal belongs and
exactly what Channels Out's own "omni (W)" LFE feed takes back out; the
right-click menu can **ignore** it instead. Every channel encodes at unity, as
the sources of Source4 In do: nothing is attenuated to make room, so mind the
levels when many channels carry loud material at once.

- **Width**: 14 HP
- **In**: 1 to 16, POLY — **Out**: AMB
- **Switch**: ambisonic order (1, 2, 3)
- **Buttons**: previous / next layout, previous / next table page

## Decoders

Modules that turn an sound field back into something we can listen to (input: an
ambisonic signal --- output: one or more regular audio channels suitable for
playback).

**Levels and the ambisonic order.** Encoding a patch at a higher order should
not change how loud it is. [Stereo Out](#sp4t-stereo-out),
[Ears Out](#sp4t-ears-out) and [Channels Out](#sp4t-channels-out) therefore
come out at the same overall level whatever the order of their input, give or
take a decibel. What moves instead is a single source aimed straight at a
speaker: it gets *louder* as the order rises and the decoding sharpens around
it. That is the trade, and it is the same one every decoder here makes.

[Beams Out](#sp4t-beams-out) deliberately does the opposite. Its outputs are
virtual microphones rather than speaker feeds, and a sharper microphone really
does pick up less of a diffuse field, so what stays put there is the level of a
source on the beam. [XY-MS Out](#sp4t-xy-ms-out) and [UHJ Out](#sp4t-uhj-out)
read 1st order only, so the question does not arise for them — the
**Diffuse-field level compensation** in XY-MS Out's menu is about its pattern
and spread, not about the order. Stereo Out has a switch of the same name,
which does concern the order and is on by default.

### SP4T Stereo Out

```{image} images/modules/SP4TStereoOut.svg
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
[Ears Out](#sp4t-ears-out) module instead (binaural decoding, more
CPU-hungry).

**Decoding order**, in the right-click menu, says how much of the input the two
virtual speakers are fed from:

- **Auto**: the order of the input, whatever it carries. See below — it is
  the striking one, not the sensible one.
- **1st** (the default): what a pair of speakers can really carry, which is
  how [Channels Out](#sp4t-channels-out) treats a two-speaker layout.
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
[Channels Out](#sp4t-channels-out) and [Ears Out](#sp4t-ears-out). Turning it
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

- **Width**: 4 HP
- **In**: AMB, SPREAD CV — **Out**: L, R
- **Knob**: SPREAD (0–90°, default 45°), with a CV input and a trim
- **Menu**: decoding order (auto, 1st — the default, 1st Mid/Side), max-rE
  weighting (on), diffuse-field level compensation (on)

### SP4T Ears Out

```{image} images/modules/SP4TEarsOut.svg
:alt: SP4T Ears Out
:class: module-panel
```

*Decodes the sound field to headphones (binaural).*

A binaural decoder, for listening to the whole field over headphones. It has no
head tracking of its own, but you can use the [Rotate](#sp4t-rotate) module
before it to turn the scene.

Binaural decoding is usually aimed at monitoring with headphones: it is designed
assuming complete acoustic isolation between the left and right channels; it
also usually introduces phase shifts and/or applies distinct gain and
colouration between the L/R channels for simulating 3D perception. For other
kinds of monitoring or for further patching of the L/R outputs, it is
recommended to use another stereo decoder such as [Stereo
Out](#sp4t-stereo-out), [XY-MS Out](#sp4t-xy-ms-out) or [UHJ
Out](#sp4t-uhj-out).

Multiple decoding options are available via the module context menu. Note that
some algorithms are included here for completeness, but may not yield good
results or may have more latency.

- **Decoding method**: least-squares (the default), least-squares +
  diffuse-field EQ and spatial resampling keep the measured HRTF phase ;
  time-alignment and magnitude least-squares refit the magnitude above about 2
  kHz and do introduce extra latency.
- **Max-rE weighting**: tapers the higher orders, for a steadier image at the
  cost of a little sharpness.
- **Diffuse-field covariance matching**: restores the high-frequency energy that
  truncating the ambisonic order loses.
- **Truncation EQ**: the same correction as a single gain curve, for the
  least-squares decoder only. It is skipped while covariance matching is on.

The last line of the context menu reports the latency of the decoder (for
informational purposes).

- **Width**: 4 HP
- **In**: AMB — **Out**: L, R

### SP4T XY-MS Out

```{image} images/modules/SP4TXY-MSOut.svg
:alt: SP4T XY-MS Out
:class: module-panel
```

*Decodes the sound field to stereo with a pair of virtual coincident
microphones (X/Y or M/S).*

Renders the sound field as if it had been recorded with a pair of coincident
microphones placed at the centre of the scene, in the horizontal plane. The
switch picks the pair:

- **X/Y**: two identical microphones, angled apart by **SPREAD** (the angle
  between each of them and the front axis).
- **M/S**: a forward-facing mid microphone and a sideways (left-facing)
  figure-8, **SPREAD** setting their balance, i.e. the stereo width — 0° is the
  mid microphone alone (mono), 45° the classic M/S balance, 90° the side
  microphone alone.

**PATTERN** sweeps the microphone pattern continuously from omni through
cardioid and hypercardioid to figure-8, so all the classic coincident
techniques are available from the same two knobs (see the table below). In M/S
mode it is the pattern of the mid microphone; the side one is always a
figure-8.

| Pattern | PATTERN | Front/rear pickup |
|---|---|---|
| Omni | 0 | equal all around |
| Subcardioid | 0.3 | front-weighted, no null |
| Cardioid | 0.5 | null at the rear |
| Supercardioid | 0.634 | nulls at ±125°, small inverted rear lobe |
| Hypercardioid | 0.75 | nulls at ±110°, larger inverted rear lobe |
| Figure-8 | 1 | nulls at the sides, rear lobe inverted |

The screen draws the two patterns in the horizontal plane, on a fixed scale
where the outline circle is a gain of 1 and the graticule circle a gain of 0.5,
so a change of level shows as the lobes growing or shrinking. Lobes of inverted
polarity are dashed. The active mode is named in the bottom left corner and the
pattern, abbreviated, in the bottom right one — prefixed with `~` while the
knob sits between two named patterns. The LED in each capsule of the drawing
below shows the level of that microphone.

The module takes an input of any order but uses only the first-order horizontal
channels. This is exact rather than a shortcut: a first-order microphone only
picks up the first-order part of the sound field. There is no orientation
control — use the [Rotate](#sp4t-rotate) module before this one to aim or tilt
the pair. For a loudspeaker-panning rendering, see
[Stereo Out](#sp4t-stereo-out); for headphones, see [Ears Out](#sp4t-ears-out).

Turning **PATTERN** up also makes the microphones quieter in a diffuse field,
by up to 4.8 dB for a figure-8. The "diffuse-field level compensation" option
of the right-click menu takes that out, so that the overall loudness stays
roughly the same across the range. It is off by default: the plain microphone
behaviour is the reference.

Usual techniques:

| Technique | Mode | PATTERN | SPREAD | What it captures / stereo image | Mono and phase |
|---|---|---|---|---|---|
| X/Y cardioid 90° | X/Y | 0.5 | 45° | Front-weighted, rear rejected. Stable, fairly narrow image, little room sound. | Excellent mono, no inverted lobes. |
| X/Y cardioid 110–135° | X/Y | 0.5 | 55–67.5° | Wider image, slightly weaker centre. | Very good; the centre drops a little in mono. |
| X/Y super/hypercardioid | X/Y | 0.634–0.75 | 50–60° | Tighter, more focused image; the small rear lobes add some room sound. | Rear sources partly inverted: diffuse, slightly phasey. |
| Blumlein | X/Y (or M/S with a figure-8 mid) | 1 | 45° | Full 360° pickup. Very accurate front image; rear quadrant mirrored (rear-left shows up on the right); lots of room sound. | Side quadrants inverted between L and R: phasey reverb, side sources vanish in mono. |
| M/S cardioid | M/S | 0.5 | 30–60° | Natural image, width adjustable with SPREAD; centre always solid. | Perfect: the mono sum is the mid microphone. |
| M/S hypercardioid | M/S | 0.75 | 30–60° | Drier, more focused centre. | Mid rear lobe inverted; mono still clean. |
| M/S omni | M/S | 0 | 45° | Equivalent to two back-to-back cardioids at ±90°: very wide and spacious, room sound from all around, vague centre. | Mono = omni, very clean. |
| M/S figure-8 | M/S | 1 | any | Identical to an X/Y figure-8 pair at ±SPREAD (Blumlein at 45°). | As Blumlein. |
| Omni / subcardioid pair | X/Y | 0 / 0.3 | any | Omni gives plain mono; subcardioid a very roomy, narrow image. | Clean. |

All these techniques are coincident: L and R differ only in level and polarity,
never in time, so there is no comb filtering in mono. Mono issues come only
from inverted lobes (supercardioid, hypercardioid, figure-8), which partly
cancel and make some sources or reverb sound phasey. In M/S mode, **SPREAD**
never changes what reaches the mono sum (always the mid microphone, scaled down
as the spread goes up), so the width can be adjusted without affecting mono
compatibility; this is not the case in X/Y mode. The virtual microphones have
ideal, frequency-independent patterns: with a recording made by a real
first-order microphone, the patterns are less accurate at high frequencies.

For separate M/S processing downstream, use M/S mode at **SPREAD** 45° and any
M/S encoder after the L and R outputs: their sum and difference give back the
mid and side signals at equal level.

- **Width**: 8 HP
- **In**: AMB, PATTERN CV, SPREAD CV — **Out**: L, R
- **Knobs**: PATTERN (0–1, default 0.5 = cardioid), SPREAD (0–90°, default
  45°), each with a CV input and a trim
- **Switch**: X/Y or M/S

### SP4T UHJ Out

```{image} images/modules/SP4TUhjOut.svg
:alt: SP4T UHJ Out
:class: module-panel
```

*Decodes the sound field to two-channel UHJ stereo.*

Turns the sound field into the two channels of the standard two-channel UHJ
format (Gerzon, 1985), to be played straight through a pair of speakers or
headphones. Going from B-format to UHJ is strictly speaking an *encoding* —
UHJ carries a sound field rather than feeding speakers — but with no UHJ
decoder to follow it, the module simply ends an ambisonic chain, as Stereo Out
and Ears Out do.

Where [Stereo Out](#sp4t-stereo-out) decodes to two virtual speakers in front
of the listener, UHJ keeps the whole horizontal sound field in the phase
relationship between the two channels:

- played as plain stereo, front and side sources are sharply imaged and the
  stage often sounds wider than the speakers themselves. Rear sources are
  folded into the front stage, where they keep a less focused, recessed
  quality of their own.
- the mono sum is clean, with no comb filtering: summing L and R gives a
  single, slightly forward-oriented pickup, in which a rear source sits about
  5 dB below the same source in front.

Only the first-order horizontal channels are used: height and everything above
first order are discarded. There is no orientation control — the front is the
+X axis, so use the [Rotate](#sp4t-rotate) module before this one to aim the
field.

The wide-band +90° phase shift that UHJ is built on is made of allpass
filters, which add no latency of their own (an FIR Hilbert transformer would
need a delay of thousands of samples to reach down to 20 Hz). Their group
delay is frequency-dependent instead: negligible above a few hundred hertz,
longest at the bottom of the band. Both outputs go through filters of the same
kind, so L and R stay aligned with each other and the mono sum is unaffected;
mixing these outputs with an unprocessed copy of the same material — Stereo
Out fed from the same signal, say — may colour the low end.

A fixed make-up gain of 2 is applied to both channels, which brings a front
source within half a decibel of what Stereo Out decodes the same source to.
Being identical on L and R, it leaves the UHJ relationship between them
untouched.

- **Width**: 4 HP
- **In**: AMB — **Out**: L, R

### SP4T Channels Out

```{image} images/modules/SP4TChannelsOut.svg
:alt: SP4T Channels Out
:class: module-panel
```

*Decodes the sound field to a layout of up to 16 output channels.*

A multi-channel decoder: it turns the sound field into one signal per channel
of a layout, with optional LFE channels. Each channel has its own jack,
numbered 1 to 16, and all of them are on the **POLY** output as well, in the
same order — that one carries as many channels as the highest one in use.

A channel is a *direction*, not necessarily a speaker. Feeding a real or
virtual rig is the usual use, and many of the layout presets are named after
such rigs, but what each decoding method actually builds differs: AllRAD and EPAD
pan the field onto the directions, while SAD points a virtual microphone along
each of them. The channels are what they are made to drive.

The channel directions are typed in, not modulated: there is no CV over them.
To move a sound, modulate the sources going into an encoder
([Source4 In](#sp4t-source4-in)) or turn the whole field with
[Rotate](#sp4t-rotate). What this module gives instead is precision, through
the table of angles on the panel and a set of common layouts.

**LAYOUT** names the layout and the buttons on either side step
through the presets; clicking the name opens the list, which is also in the
right-click menu. Editing anything afterwards shows "Custom".

| Preset | Channels | |
|---|---|---|
| Stereo, LCR, Quad | 2, 3, 4 | the usual front pairs and a quadraphonic square |
| 5.0, 5.1, 7.0, 7.1 | 5 to 8 | SMPTE channel order: L R C LFE Ls Rs … |
| 5.1.4, 7.1.4 | 10, 12 | the same, with four height channels at 45° |
| Hexagon, Octagon, Ring 12, Ring 16 | 6 to 16 | horizontal rings, first channel dead ahead |
| Tetrahedron, Octahedron, Cube, Icosahedron | 4, 6, 8, 12 | regular solids, for full-sphere rigs |
| T-design 1 to 5 | 2, 4, 6, 12, 12 | spherical t-designs, every degree that fits in 16 channels |

A spherical *t*-design spreads its directions so evenly that a decoder built
on it is exact up to ambisonic order ⌊t/2⌋; degree 5 is the highest whose
design fits in 16 channels, so these stop at 2nd order. Degree 1 is the
degenerate pair, one channel ahead and one behind.

Some presets hold the same layout under two names, which is the point of
having both: the tetrahedron *is* the degree-2 design, and the degree-4 and
degree-5 designs are the same twelve directions. **LAYOUT** keeps the name you
picked until you change the layout. The octahedron and the degree-3 design are
the same six directions but hand them to the channels in a different order, so
those stay two layouts.

The table below it holds the 16 channels, four at a time; **PAGE** turns to the
next four and the LEDs between the buttons show where you are. Each row is one
channel:

- **AZ** and **ELEV** are the direction of the channel, in degrees — azimuth
  positive to the left, elevation positive upwards. Type a value and press
  Enter. Setting one of the two on an unused channel sets the other to zero, so
  that a row is never half filled in.
- **LFE** turns the channel into an LFE feed, which has no direction of its
  own. Click it, or press Space once it has the focus. Turning it off again
  brings back the angles the channel had.
- Emptying a field, or "Clear channel" in the row's right-click menu, gives the
  channel up: it then shows `---` and stays silent, even when channels above it
  are in use.

Tab and Shift-Tab walk along the angle fields, skipping the LFE rows and
turning the page at either end. Out-of-range values are clamped and anything
unparsable goes back to what it was.

The screen above shows where the channels point, each labelled with its
number; the LFE channels are listed in the corner instead, having no direction.
The view modes and the label size of the right-click menu are the same as on
the encoders. **Show current page only**, in that menu, narrows the screen to
the four channels of the page the table is on, which is worth having when
sixteen labels crowd the view; it is off by default.

The decoder is designed with the
[Spatial Audio Framework](https://github.com/leomccormack/Spatial_Audio_Framework),
as SPARTA's AmbiDEC is, but it runs in the time domain and so adds no latency.
Three methods are on the right-click menu:

- **AllRAD** (the default) maps the field onto a dense virtual array and pans
  that onto the channels of the layout with VBAP. The most forgiving of an
  irregular or incomplete layout, and the one to keep unless there is a reason
  not to.
- **EPAD** preserves the energy of the field, which suits a regular layout.
- **SAD** is a sampling decoder — one virtual microphone per channel. The
  cheapest and the bluntest.

**Max-rE weighting** (on by default) trades a little localisation sharpness
for a steadier image away from the sweet spot. With dual-band decoding on it
becomes one switch per band: the textbook arrangement weights the high band
only, the ear taking its direction from energy up there and from amplitude
further down.

The decoding order is capped by what the layout can carry: a horizontal ring
needs 2N+1 channels for order N, a full-sphere layout (N+1)². A 3rd-order signal
on a quad is decoded at 1st order, and the extra channels are simply not used.

**Dual-band decoding** (off by default) splits the signal at the **crossover
frequency** (200 to 1600 Hz, 800 by default) and decodes each half its own way:
the low band with amplitude matching, which is what the ear uses for direction
down there, the high band with energy matching. Each band also gets its own
order and its own max-rE switch, so the low one can be left broad and the high
one sharp. The split is a 4th-order Linkwitz-Riley crossover with no latency of
its own; expect the per-channel level of the low band to sit well below the
high one, the low band being spread over more channels on purpose.

**LFE feed** decides what the LFE channels carry: silence by default, or the
omni (W) channel through a 120 Hz low-pass. Every LFE channel carries the same
signal.

Levels follow the usual convention: a source at 5 V comes out below 5 V on
every channel, whatever the layout and order.

For a rig of more than 16 channels, or for bass management and distance
compensation, decode outside of VCV Rack with dedicated tools instead.

- **Width**: 14 HP
- **In**: AMB — **Out**: 1 to 16, POLY
- **Buttons**: previous / next layout, previous / next table page

### SP4T Beams Out

```{image} images/modules/SP4TBeamsOut.svg
:alt: SP4T Beams Out
:class: module-panel
```

*Decodes the sound field with up to 16 virtual microphones pointed in
arbitrary directions.*

A multi-beam decoder: each output is one virtual microphone (a *beam*) placed
at the centre of the scene and pointed where you tell it, i.e. what such a
microphone would pick up. Each beam has its own jack, numbered 1 to 16, and
all of them are on the **POLY** output as well, in the same order — that one
carries as many channels as the highest beam in use.

This is the same idea as SPARTA's Beamformer and is built on the same
[Spatial Audio Framework](https://github.com/leomccormack/Spatial_Audio_Framework)
beam weights, with at most 16 beams and no latency: the beams are applied
sample by sample in the time domain.

The beam directions are typed in, not modulated: there is no CV over them. To
steer the beams, turn the whole field with [Rotate](#sp4t-rotate) before this
module. For a coincident stereo pair with a continuously variable first-order
pattern, see [XY-MS Out](#sp4t-xy-ms-out); to decode onto a speaker layout,
see [Channels Out](#sp4t-channels-out), whose SAD method is itself a beam per
channel.

**LAYOUT** names the beam layout and the buttons on either side step through
the presets; clicking the name opens the list, which is also in the right-click
menu. Editing anything afterwards shows "Custom". The presets are the
geometries of Ambisonic microphone arrays, each one in the same directions and
the same order as the [Channels Out](#sp4t-channels-out) preset of the same
solid, so a beam layout and a speaker layout of one solid match channel by
channel. Arrays of more than 16 capsules are left out.

| Preset | Beams | |
|---|---|---|
| Tetrahedral (the default) | 4 | the capsules of a tetrahedral (A-format) microphone, in the usual A-format order: front-left-up, front-right-down, back-left-down, back-right-up |
| Octahedral | 6 | front, left, back, right, up, down |
| Cubic | 8 | the corners of a cube, the top face first |
| Icosahedral | 12 | up, a ring of five at 26.6°, a ring of five at −26.6°, down |

The table below holds the 16 beams, four at a time; **PAGE** turns to the next
four and the LEDs between the buttons show where you are. **AZ** and **ELEV**
are the direction the beam looks in, in degrees — azimuth positive to the left,
elevation positive upwards. Type a value and press Enter. Setting one of the
two on an unused beam sets the other to zero, so that a row is never half
filled in; emptying a field, or "Clear beam" in the row's right-click menu,
gives the beam up, and it then shows `---` and stays silent even when beams
above it are in use. Tab and Shift-Tab walk along the fields, turning the page
at either end; out-of-range values are clamped and anything unparsable goes
back to what it was.

All the beams share one **PATTERN** and one **ORDER**. The order sets how
sharp they are, roughly 30 to 40% narrower per order; the pattern decides how
that width is traded against what comes in from the sides and the rear:

| Pattern | Width | Side and rear lobes |
|---|---|---|
| Cardioid (the default) | the widest | a null straight behind and no inverted lobe |
| Hypercardioid | the sharpest | the largest, some of them of inverted polarity |
| Max-rE | in between | much smaller than the hypercardioid's |

At order 1 these are the classic first-order microphone patterns — cardioid,
hypercardioid, and close to a supercardioid for max-rE — so the module can
render the virtual capsules of a real Ambisonic microphone: the Tetrahedral
preset at **ORDER** 1 with a cardioid pattern gives the four capsules of a
tetrahedral microphone, i.e. an A-format signal.

**ORDER** is **AUTO** by default, which takes the order of the input, i.e. the
sharpest beams it allows, at full level. Setting it to 1, 2 or 3 below the
order of the input gives exactly the beams of that order, deliberately wider,
the higher input channels going unused. The beams can't be sharper than the
input signal allows: set above the order of the input, they come out quieter
and their shape changes slightly, with more sound picked up from behind.

| Level in the look direction | 2nd order on a 1st-order input | 3rd on 1st | 3rd on 2nd |
|---|---|---|---|
| Cardioid | −1.6 dB | −3.1 dB | −0.4 dB |
| Hypercardioid | −7.0 dB | −12.0 dB | −5.0 dB |
| Max-rE | −4.1 dB | −7.8 dB | −2.4 dB |

The screen above shows where the beams point, each labelled with its number,
and says "NO BEAM" while none is in use. The view modes and the label size
of the right-click menu are the same as on the encoders, and **Show current
page only** narrows the screen to the page the table is on, as it does on
[Channels Out](#sp4t-channels-out).

The beam itself is drawn on a small card in the bottom left corner of that
screen: the horizontal cross-section of the pattern, seen from above and
pointing up (front) whatever the view, on a dB scale running from 0 dB at the
outer edge down to −30 dB at the pivot. A linear scale would make the higher
orders of the three patterns look alike; what tells them apart is the side and
rear lobes, which are tiny in linear. Lobes of inverted polarity are drawn as
a dim plain line.

What the card shows is the beam **ORDER** and **PATTERN** ask for — with
**AUTO**, the beam of the order of the incoming signal — and not what an
**ORDER** above the order of the input actually comes out as, which is the
table above. The card covers a good part of the directions, so it is only up
when it has something to say: it appears whenever the pattern or the order of
the beams changes and fades out after a couple of seconds, leaving the view
clear the rest of the time.

Hypercardioid and max-rE beams have side and rear lobes of inverted polarity:
a sound sitting in one of those comes out with its polarity flipped. The beams
also have ideal, frequency-independent patterns. With a recording from a real
microphone array they are less accurate at low frequencies, where the higher
orders of the recording are weaker, and above the spatial aliasing frequency of
the array.

Levels follow the usual convention: a source at 5 V in the direction of a beam
comes out at 5 V on that beam, whatever the order and the pattern.

- **Width**: 14 HP
- **In**: AMB — **Out**: 1 to 16, POLY
- **Buttons**: previous / next layout, previous / next table page
- **Displays**: LAYOUT, ORDER (AUTO, 1, 2, 3), PATTERN (cardioid,
  hypercardioid, max-rE), each opening its list when clicked

## Processors

Modules that act on the sound field as a whole (input: an ambisonic signal ---
output: the processed ambisonic signal).

### SP4T Rotate

```{image} images/modules/SP4TRotate.svg
:alt: SP4T Rotate
:class: module-panel
```

*Rotates the whole sound field.*

An exact, lossless rotation of the 3D sound field encoded in the input ambisonic
signal, around the three axes:

| Angle | Axis | What it does | Range |
|---|---|---|---|
| **Yaw** | Z (vertical) | turns the scene left/right | ±180° |
| **Pitch** | Y (left–right) | tilts the scene up/down | ±90° |
| **Roll** | X (front–back) | tilts the scene sideways | ±180° |

The three CV inputs are normalled from left to right, so one CV can drive all
three angles, each through its own attenuverter and `+`/`-` direction switch.

The screen shows the original X,Y,Z axes (grey) and the rotated X',Y',Z' axes
(orange).

- **Width**: 8 HP
- **In**: AMB — **Out**: AMB
- **Knobs**: YAW, PITCH, ROLL, each with a CV input, a trim and a direction
  switch

### SP4T Flip

```{image} images/modules/SP4TFlip.svg
:alt: SP4T Flip
:class: module-panel
```

*Mirrors the sound field across one or more axes.*

Each button flips the field across the X (front–rear), Y (left–right) or Z
(top–bottom) axis. The **DRY/WET** knob blends the result with the original
field using either an equal-power or a through-zero crossfade, whichever the
first switch selects.

The second switch selects the behaviour of the buttons and CV inputs: MOM
(momentary / gate) or LATCH (latching / trigger, the default).

- **Width**: 6 HP
- **In**: AMB, one gate/trigger CV per axis — **Out**: AMB
- **Buttons**: X, Y, Z
- **Knob**: DRY/WET, with a CV input and an attenuverter

### SP4T Blur Sharp

```{image} images/modules/SP4TBlurSharp.svg
:alt: SP4T Blur Sharp
:class: module-panel
```

*Blurs or sharpens the sound field.*

Changes how sharply the field is drawn without changing the ambisonic order (the
output signal has as many channels as the input signal).

**AMOUNT** controls blur vs. sharpen: left blurs, right sharpens and the middle
passes the signal through untouched.

Blurring reduces the apparent spatial resolution of the sound field and makes it
more uniform (full left = omni-directional) while sharpening does the opposite
and narrows the spatial image (full right = almost only directional). This
module is similar to a DJ-style filter (low-pass vs. high-pass), but instead of
filtering the frequencies of an audio signal, it filters the directions of an
ambisonic-encoded sound field.

Blurring is achieved by fading the higher-order ambisonic (HOA) channels until
only the first W channel (omni-directional) is left. To prevent the output
signal from getting too quiet, the gains of the lower-order channels are
increased as the higher orders fade. A trade-off is made between full
compensation (preserving the energy of the sound field) and no compensation at
all, which also avoids the output signal getting too hot and clipping.

The **SLOPE** control is used only when blurring; it sets how wide the fade
between HOA channels is, from nearly step-like muting to a soft progression. It
also has no effect on a 1st-order ambisonic signal.

- **Width**: 4 HP
- **In**: AMB, AMOUNT CV, SLOPE CV — **Out**: AMB
- **Knobs**: AMOUNT (−100% blur to +100% sharpen, default 0), with a CV input
  and an attenuverter; SLOPE (0.25 to the order of the input, default 1), with
  a unipolar CV input

### SP4T Focus

```{image} images/modules/SP4TFocus.svg
:alt: SP4T Focus
:class: module-panel
```

*Keeps or removes the sound that arrives from one direction.*

A spatial filter. One beam — a virtual microphone, as on
[Beams Out](#sp4t-beams-out) — is pointed at the direction set by **AZ** and
**ELEV**, and the switch says what to do with what it picks up:

- **KEEP**: only the sound from that direction comes out. A spatial
  band-pass.
- **CUT**: that sound is taken out and everything else stays. A spatial
  band-reject.

**ORDER** and **PATTERN** set how wide the beam is, which is the **Q** of this
filter: the same two settings as on [Beams Out](#sp4t-beams-out), with the
same displays and the same card drawn over the screen. The beam also leaves on
the **BEAM** jack as plain audio, and the filtered field on **AMB**.

What the module computes, with `b` the beam, `u` the target direction and `w`
the **DRY/WET** setting:

    BEAM = b x LEVEL / 10 V
    F    = BEAM re-encoded at u
    AMB  = (1 - w) x in + w x F   (KEEP)
    AMB  = in - w x F             (CUT)

In **KEEP** the output is the beam put back where it came from, so off-target
sound is gone and what is kept collapses to a point: a spotlight rather than a
scene. **DRY/WET** mixes it back with the original field.

In **CUT** the beam is subtracted instead. A plane wave from the target then
cancels exactly — at any order, with any pattern, broadband, with no delay and
no comb filtering — because a beam has unity gain in the direction it looks
in, so what is subtracted is exactly what came in. **DRY/WET** becomes the
depth of the cut: fully wet removes the source, halfway brings it down by
about 6 dB.

Two things follow from the beam being the filter:

- **The hole in CUT is as wide as the beam.** A source 30° off target has a
  scaled copy of itself subtracted at the target direction, so it loses level
  and its image pulls towards the target. A spatial notch is a beam the way a
  frequency notch is an allpass minus a band-pass. **CUT** therefore wants the
  highest order the input carries; at 1st order it removes most of the scene.
- **Hypercardioid and max-rE beams have side and rear lobes of inverted
  polarity.** In **KEEP**, a sound sitting in one of those comes out inverted
  at the target direction; in **CUT** it is *added* at the target rather than
  removed. Cardioid has no inverted lobe.

**ORDER** cannot make the beam sharper than the input allows: set above the
order of the input it is capped there. This is the one difference from
[Beams Out](#sp4t-beams-out), which lets a beam above the input order come out
quieter — here that would leave the target only partly cancelled in **CUT**.
The display keeps showing what was asked for, and the card over the screen
draws the beam actually applied.

**LEVEL** is a VCA on the beam, 0 V to 10 V for a gain of 0 to 1, normalled to
10 V so that the beam passes untouched with nothing patched. It is the way to
gate the filter: [Probe](#sp4t-probe)'s **ON AXIS** output patched in opens it
only while something is actually sounding at the target direction, which in
**CUT** means the neighbouring sound is damaged only in the moments the cut
buys something. There is no smoothing of its own — Probe's outputs are already
slew-limited, and a stepped CV steps the beam, as it would through any VCA.

**AZ** and **ELEV** work as on [Stereo In](#sp4t-stereo-in) and
[Probe](#sp4t-probe): the knob plus the CV through its attenuverter, 5 V
spanning 180° of azimuth or 90° of elevation. That is the scale of
[Follow](#sp4t-follow)'s **AZ** and **ELEV** outputs, so Follow patches
straight in with the attenuverters at 100% — the filter then tracks whatever
Follow is hearing. The attenuverters start at zero, so a CV does nothing until
they are turned up. The right-click menu has the azimuth direction
(positive to the left by default, the ambisonic convention Follow outputs).

In **CUT** the **BEAM** output carries what was taken out while **AMB** carries
everything else, which makes the module a spatial splitter: pull a source out
of a field, process it on its own, and encode it back somewhere else.

The screen shows the target direction, marked **B** in the green of the beam,
circled while the switch is on **CUT** to say that this is the direction being
taken out. It follows the knobs and the CVs, so a modulated target can be
watched moving. The view modes and the label size of the right-click
menu are the same as on the encoders.

Throwing the **KEEP** / **CUT** switch crossfades between the two over 5 ms
rather than jumping, so it does not click: fully wet, with a source on target,
the two modes are a whole signal apart.

Levels follow the usual convention: a source at 5 V in the target direction
comes out at 5 V on **BEAM**.

- **Width**: 10 HP
- **In**: AMB, AZ CV, ELEV CV, DRY/WET CV, LEVEL — **Out**: BEAM (audio), AMB
- **Knobs**: AZ (±180°, default 0°), ELEV (±90°, default 0°) and DRY/WET (0 to
  100%, default 100%), each with an attenuverter and a CV input
- **Switch**: KEEP / CUT
- **Displays**: ORDER (AUTO, 1, 2, 3), PATTERN (cardioid, hypercardioid,
  max-rE), each opening its list when clicked
- **Menu**: azimuth direction, beam order, beam pattern, 3D view mode, label
  scale

## Utilities

Utility modules to look at a sound field, to mix whole sound fields, and to
split, merge or process (groups of) ambisonic channels independently of each
other. Some modules accept any polyphonic cable (not necessarily carrying an
ambisonic signal).

### SP4T Power Map

```{image} images/modules/SP4TPowerMap.svg
:alt: SP4T Power Map
:class: module-panel
```

*A map of where the sound comes from.*

Shows, on a large screen, how much sound arrives from each direction of the
sphere, as a colour map. It only looks: the input is passed through to the
**AMB** output unchanged and with no latency, so the module can sit anywhere in
a patch, in line with the signal it watches. There is no CV output — this is a
display; [Follow](#sp4t-follow) is the module that tracks a direction.

The idea is SPARTA's PowerMap, built on the same
[Spatial Audio Framework](https://github.com/leomccormack/Spatial_Audio_Framework)
maps, with one difference: the map is computed from a single broadband
covariance matrix instead of one per frequency band. No filterbank and no frame
means no latency and very little work on the audio thread, which only
accumulates that matrix. The maps themselves are computed on a thread of their
own, about sixty a second, and only while the screen is on show.

**VIEW** picks the projection, either from the display (click it) or from the
right-click menu:

| View | |
|---|---|
| Hammer (the default) | the whole sphere in one equal-area oval, the front in the middle and the left on the left, so areas compare honestly across the map |
| Circles | three discs side by side: the side view seen from the right of the listener (front on the right), the top view seen from above (front up, left on the left) and the front view seen from behind the listener (left on the left). Each carries the two axes of its own view as arrows, as the screens of the encoders do, and folds two hemispheres onto itself, showing the louder of the two along every line of sight, so no source is ever hidden behind another |
| Cartesian | azimuth across, from 180° on the left to −180° on the right with the front in the middle, and elevation up the side. The flattest to read, at the price of poles stretched the whole width |

**METHOD** picks how the map is computed. The first two are beamformers and
give true relative levels; the last two are subspace methods, whose peaks say
where sources are but not how loud they are:

| Method | |
|---|---|
| PWD (the default) | plane-wave decomposition: the power a beam steered in each direction picks up, using the same max-rE weights as [Beams Out](#sp4t-beams-out). The honest one, and the blurriest |
| MVDR | minimum-variance distortionless response: a beam that nulls whatever else is in the field, so sharper than PWD, and still a power |
| MUSIC | a subspace method: very sharp peaks at the source directions |
| Min-norm | a subspace method like MUSIC, with sharper peaks still |

**RANGE** sets the dynamic range on screen, from the top of the colour scale
below the map down to its floor at the left end, 10 to 60 dB, 35 dB at twelve
o'clock. That default suits the absolute scale the screen starts on: a field at
full level fills most of the scale, and a quiet one dims away rather than
falling off the bottom at once.

On the **relative** scale the two families of methods want opposite ends of the
knob, so it is the control to reach for first after changing **METHOD**. A
beamformer map is wide: with two sources at 3rd order about a quarter of the
sphere sits within 12 dB of the peak, and at 1st order a beam covers so much of
the sphere that nearly all of it does — turn **RANGE** down to about 12 dB or
the map is bright everywhere and flat. The subspace maps are the other way
round: their peaks are so narrow that at 3rd order under a thousandth of the
sphere sits within 12 dB of the peak, so they want 36 to 48 dB before anything
but the peaks shows at all.

What 0 dB at the top of the scale means is the **Scale** entry of the
right-click menu:

- **Absolute** (the default) reads the map against a fixed 5 V RMS, the
  full-scale audio level of the plugin's meters, so a quiet sound field shows
  as a quiet sound field and the map goes dark when the sound stops. A source
  at Rack's 5 V peak is a sine of 12.5 V², so it reads −3 dB, as it would on
  any RMS meter; halving its level moves the map 6 dB down the colour scale.
  This works because PWD and MVDR are genuine powers: the peak of the map is
  the mean square a virtual microphone pointed that way would pick up.
- **Relative** normalizes the map to its own peak: 0 dB is the loudest
  direction, whatever the loudness of the field. A quiet field and a loud one
  with the same sources then give exactly the same map, which is what you want
  for reading the *shape* of a field at any gain.

MUSIC and min-norm have no level in them at all — a pseudo-spectrum is not a
power — so they are read against their own peak whichever is selected. The
right end of the colour scale says which is in force: **0 dB** on the absolute
scale, **PEAK** otherwise.

A field below about −100 dB re 5 V counts as silent, and the map is then blank
on either scale.

**TIME** is how long the covariance matrix is averaged over, i.e. how fast the
map follows the sound: 5 ms to 2 s on a logarithmic scale, 100 ms at twelve
o'clock. Short times twitch with every transient; long ones settle into the
average direction of a moving source.

The sixteen LEDs under the right end of the screen are the ACN channels of the
input, one column per order — four, then five, then seven — each showing the
level of its channel. How many columns light up is the order of the signal on
the cable: four LEDs for 1st order, nine for 2nd, all sixteen for 3rd.

**FREEZE** holds the map on screen. The switch beside its CV input sets what the
button and the input do: in **LATCH** a click or a trigger toggles the freeze,
in **MOM** the map is frozen only while the button or the gate is held. The CV
sets the state of the button, as a click does, so the lit cap always shows
whether the screen is frozen, and the freeze is saved with the patch. The
analysis carries on in the background while frozen, so unfreezing shows the
current sound field at once; **RANGE**, the view and the colour map still apply
to the frozen map.

The right-click menu holds the rest:

- **Analysis order**: **AUTO** by default, i.e. the order of the input, which is
  the sharpest map it allows. Setting 1, 2 or 3 below that gives the map that
  order of input would have produced, deliberately blurrier; above it there is
  nothing to analyse, so it is clamped.
- **Number of sources (MUSIC / min-norm)**: how many sources those two assume,
  1 to 8 (capped at half the number of input channels, as in SAF). Greyed out
  with PWD and MVDR, which have no use for it.
- **High-pass** (off, 100, 200 or 500 Hz) and **low-pass** (off, 2, 4 or 8 kHz)
  restrict the analysis to a frequency range — e.g. to keep rumble out of the
  map. They are 2nd-order Butterworth filters applied equally to every channel,
  so they never distort the field, and they change nothing of the **AMB**
  output.
- **Scale**: **Absolute** (the default) or **Relative**, as above.
- **Colour map**: **Inferno** (the default) is matplotlib's perceptually
  uniform map, which runs from a near-black that blends into the screen up
  through purple and orange to a pale yellow; equal steps of colour are equal
  steps of level, so levels can be read off the scale. **Ayu** runs from the
  screen colour showing through, via blue and green, to orange and red:
  deliberately not uniform, so that most of a subspace map shows in blue and
  only the centres of its peaks reach the warm colours.
- **Show map labels** turns the direction names and the graticule numbers off;
  the graticule itself stays.

Worth knowing when reading a map:

- It shows directions, not distances — like ambisonics itself.
- How sharp it can get depends on the order of the input. At 1st order every
  method is blurry, and PWD shows little more than the main direction.
- PWD steers a **max-rE** beam rather than the maximum-directivity
  hypercardioid SPARTA uses. Its main lobe is a little wider, but its side and
  rear lobes are far smaller — and squaring a beam into a power shrinks them
  again — so a loud source no longer leaves a ghost of itself on the far side
  of the map. The levels it reports are unaffected.
- MUSIC and min-norm assume a number of sources: with too few, a source can
  vanish from the map; with too many, spurious peaks appear. Their height means
  nothing — use PWD or MVDR to compare levels.
- The analysis is broadband, so sources playing the same signal (a sound and
  its reflections, or one mono source panned to two places) look like one to
  MVDR, MUSIC and min-norm, which can then put the peak between them.
- On the **relative** scale, and always with the subspace methods, how much of
  the map lights up is **RANGE** and not level: the map is normalized to its
  own peak, so a quiet field looks exactly like a loud one. Turn **RANGE** down
  until the lobes stand out.
- The screen says "NOT AMBISONIC" for a cable with fewer than 4 channels. With
  nothing patched it shows the empty graticule, and a silent field leaves the
  map blank.

- **Width**: 18 HP
- **In**: AMB, FREEZE CV — **Out**: AMB
- **Knobs**: RANGE (10 to 60 dB, default 35 dB), TIME (5 ms to 2 s
  logarithmic, default 100 ms), both centred on their default
- **Displays**: VIEW (cartesian, Hammer, circles), METHOD (PWD, MVDR, MUSIC,
  min-norm), each opening its list when clicked
- **Button**: FREEZE, with a MOM/LATCH switch
- **LEDs**: 16, one per ambisonic channel of the input

### SP4T Follow

```{image} images/modules/SP4TFollow.svg
:alt: SP4T Follow
:class: module-panel
```

*Tracks the Direction of Arrival (DoA) of a source in the sound field.*

This analyser module estimates the direction from which the strongest sound of
the input **AMB** field arrives -- i.e., its **Direction of Arrival** (DoA) --
returned via the bipolar CV outputs **X**, **Y**, **Z** (unit vector) and
**AZ**, **ELEV** (direction angles) after applying **SLEW**.

```{note}
To better understand how this module behaves, please refer to the notes below
explaining the broadband method used here to estimate DoA and to what exactly
the latter corresponds. There are some caveats!

Here is a short and practical summary: FOLLOW performs reliably when the input
sound field is clearly dominated by a single source / plane wave (e.g., a mono
point source encoded with [Stereo In](#sp4t-stereo-in), or a single voice that
is clearly distinct from the diffuse ambience it has been recorded in).
Otherwise, the behaviour of this module may appear erratic, depending on the
input sound field. A higher-order ambisonic sound field (and higher
*analysis order* settings) can mitigate this... unless that
erratic behaviour is the desired effect!
```

The module screen shows two dynamic arrows:

- grey-ish arrow: the *analysis* direction ("instantaneous" reaction, bounded by
  the *analysis time*).
- green arrow: the *slew* direction (equal or slower reaction time), which is
  the one returned via the CV outputs.

The slew arrow catches up with the analysis arrow by travelling along great
circles on the sphere (shortest path), such that **X**, **Y**, **Z** always
represent a unit vector. The overall travelling time is set via **SLEW** and the
switch selects how the angle left to travel decreases over time, as drawn by the
two icons beside it:

- linear: constant angular speed
- exponential: fast at first, then levelling off

The **SLEW** knob has a logarithmic interval between 1 ms and 10 seconds (default:
100 ms, at twelve o'clock). The CV input is bipolar: a ±5 V CV signal sweeps the
whole range from the default value.

The unipolar CV output **D/T** (Direct-to-Total energy ratio) represents how
"focused" the field is. An output of +10 V corresponds to a single, coherent
source while 0 V corresponds to a diffuse field (well... that's true for a single
plane wave dominated sound field analysed at order 1, but not necessarily true
for a complex sound field analysed at higher orders, see below).

In the absence of an input ambisonic signal (no cable connected to **AMB**,
nothing to analyse), the analysis direction is reset to the front (both **AZ**
and **ELEV** equal 0). When the input becomes silent, it stays at the last
estimated DoA and **D/T** falls back to 0.

**FREEZE** holds the slew direction and its CV outputs, while the analysis is
still running (note: **D/T** output is not frozen). Note that a frozen direction
stays frozen when pulling the **AMB** cable (no reset). The default behaviour of
the **FREEZE** button (CV) is latching (trigger) and can be changed to momentary
(gate) via the context menu.

Some notes below on how DoA estimation works, and some important caveats.

DoA is the direction of an intensity vector, which represents the net direction
of active acoustic energy flow, derived from sound pressure and particle
velocity and measured over a given time interval (i.e., the *analysis time*).
The computation of that vector depends on the *analysis order*:

- At 1st order, the pseudo-intensity vector (PIV) is computed directly from the
  full-sphere sound field.
- At 2nd and 3rd orders: the sphere is first partitioned into sectors by
  beamforming (max-rE weighting -- 4 sectors at order 2 and 9 sectors at order
  3). An intensity vector is then computed in each of those sectors and the one
  with the maximum energy is finally retained. This technique is called
  Spatially Localized Active Intensity (SLAI).

The computed intensity vector doesn't always point to a real sound source. In
complex sound fields, it may have different meanings, e.g.,

- Two or more similar sources at distinct directions: the direction of the
  intensity vector is a "virtual" centroid direction (average weighted by the
  energy of each source) that doesn't point to any of the real sound sources.
- Similar sources opposite each other (e.g., reverberant rooms or near
  reflective boundaries, a mono source spread and encoded with [Stereo
  In](#sp4t-stereo-in)): those sources cancel each other such that PIV's length
  tends towards zero with no meaningful direction, i.e., there's no apparent
  energy flow (standing waves). **D/T** also tends towards zero.
- Diffuse field (e.g., isotropic background noise or late reverberation): those
  uncorrelated sources may carry significant total acoustic energy, but because
  they arrive equally from all directions, their directional components cancel
  out over time. PIV's length and **D/T** both approach zero in a diffuse field
  regardless of how loud the diffuse energy is.

In the first two cases above it is recommended to set *analysis order* to 2, 3
or **AUTO** (via the context menu), since estimating the intensity vectors
independently per sector reduces the risk of interference caused by those
multiple sound sources. In the third case (diffuse field), higher order analysis
will raise the value of **D/T** (computed from the retained sector, here
providing a directional value), which may not be what you expect. Note that
*analysis order* is capped by the order of the input ambisonic field.

Another way to improve the quality of tracking in complex sound fields is to
adjust the low and high frequencies of the *analysis band* (via the context menu
as well) in order to better isolate the source to track from the rest of the
sound field. Those frequencies are used to filter the input field before it is
passed to the DoA estimator.

The *analysis time* can also be changed with the context menu. By default it is
short (20 ms), which works well with single source input sound fields. A longer
time may work better with several sources or diffuse fields.

- **Width**: 8 HP
- **In**: AMB, SLEW CV, FREEZE CV — **Out**: X, Y, Z, AZ, ELEV, D/T (CV)
- **Knob**: SLEW (1 ms to 10 s logarithmic, default 100 ms, with a CV input
  and a linear/exponential switch, linear by default)
- **Button**: FREEZE, with a CV input, latching or momentary from the menu
- **Menu sliders**: the high-pass and low-pass of the analysis band, both Off
  by default

### SP4T Probe

```{image} images/modules/SP4TProbe.svg
:alt: SP4T Probe
:class: module-panel
```

*Analyses how much energy of the sound field is concentrated around a given
direction.*

This module analyses the directivity of the input sound field **AMB** with
respect to a target direction given by **AZ** (azimuth) and **ELEV**
(elevation).

The analysis is similar to the one done in [Follow](#sp4t-follow), here taking
the target direction as a given constraint (input) rather than a free variable
(output).

```{note}
Please refer to the documentation of the [Follow](#sp4t-follow) module for details
on the analysis method and its caveats.

In short: this module performs reliably when the input sound field is clearly
dominated by a single source (single plane wave), not always otherwise.
```

It computes two CV output values:

- **D/T** (Direct-to-Total energy ratio) represents how much energy of the sound
field is coming from one (any) direction rather than arriving from all around at
once.
- **ON AXIS** is proportional to the part of that energy which is coming from
the target direction.

```{note}
Regarding **D/T**, at *analysis order* > 1 both parts of the energy ratio are
biased towards the target direction. This is done on purpose to refine the
analysis there, like a probe steered towards that direction.

Note also that at higher analysis orders the **D/T** value here may differ
from the one in [Follow](#sp4t-follow), which is steering its analysis towards
the sphere sector with the greatest measured energy.
```

When the sound field is dominated by a single coherent source, **D/T** has a
high value (10 V). If that source matches the target direction, **ON AXIS**
reaches a peak 10 V value as well, otherwise **ON AXIS** value decreases
gradually as the source moves away: 5 V at 60° off target, and 0 V at 90° and
beyond. Dialing up **Q** makes that fall-off steeper: 5 V - 60° fully
anticlockwise becomes 5 V - 33° at twelve o'clock and 5 V - 17° fully clockwise.

**ON AXIS** may be patched directly to a VCA, for example to expand or duck
an audio signal as the source gets closer to the target direction. Patched
into [Focus](#sp4t-focus)'s **LEVEL** input it does the same to that module's
beam, i.e. it opens the filter only while something is sounding at the target
direction. Coupled with a comparator module, the **ON AXIS**
CV output may be converted as a gate that stays open as long as the sound source
stays close to the target direction.

The module screen shows two dynamic arrows:

- grey-ish arrow: the directivity analysis results (arrow size is proportional
to **D/T**)
- purple arrow: the target direction (the size of the cap drawn around it
decreases as **Q** increases, and the cap is highlighted according to the **ON
AXIS** output value).

The context menu of the module provides a few options to fine tune the analysis:

- **Analysis order**: at order 1, the analysis is done equally in all
  directions. At orders 2 and 3, the analysis is guided towards the target
  direction using max-rE weighting. By default, the order is set to **AUTO**
  (i.e., the order of the input ambisonic signal).
- **Analysis time**: the interval used to compute the time-averaged sound
  field energy and intensity vector (default: 20 ms). It sets the floor of
  the reaction time of the two CV outputs.
- **Analysis band**: can be used to filter out frequencies of the input sound
  field before performing the directivity analysis. This may be useful for
  isolating the dominant sound source to analyse.

- **Width**: 8 HP
- **In**: AMB, AZ CV, ELEV CV, Q CV — **Out**: D/T, ON AXIS (CV)
- **Knobs**: AZ (±180°, default 0°) and ELEV (±90°, default 0°), each with an
  attenuverter and a CV input, plus a direction switch on AZ; Q (60° to 17°,
  default 60°) with a CV input
- **Menu**: analysis order, analysis time, and the high-pass and low-pass of
  the analysis band, both Off by default

### SP4T Mix3

```{image} images/modules/SP4TMix3.svg
:alt: SP4T Mix3
:class: module-panel
```

*Ambisonic mixer for up to three input signals.*

Sums up to three sound fields into one. Ambisonic signals are linear, so mixing
them is a channel-by-channel weighted sum: what comes out is the sound field
holding all the sources of the three inputs, at their own positions.

One column per input, each with its **level** knob, a **CV** input and its trim
(the CV attenuator above the jack). The gain of an input is

    level x clamp(trim x CV / 10 V, 0, 1)

The level knob tops out at unity — there is no boost — so the CV can only bring
an input down from where the knob sits, and three inputs at full level cannot
push the sum beyond the sum of what came in. The CV input is unipolar (0 to
10 V) and reads 10 V when nothing is patched, which is why the trim on its own
also works as a second attenuator. A level is a plain scalar on every channel
of its input, so it changes the loudness of that field and never its spatial
image; it cannot go negative, which would flip the polarity of a whole field.

Inputs of different orders mix freely: the output carries the highest order of
the patched inputs, and the channels a lower-order input does not have count as
zero. An unpatched input is skipped altogether.

The screen is a hint rather than a meter: one bar per ambisonic channel and per
input, in the colour of the input, on a 48 dB scale with a faint line every
12 dB. Ticks and the numbers 0 to 3 under them mark where each ambisonic order
starts, and the channels an input does not carry are drawn as flat dashes, so
the order of each input can be read at a glance. The right-click menu picks how
the bars are grouped:

- **Group by ambisonic channel** (the default) gives each ambisonic channel a
  group of three thin bars, with the level of the output laid over the group as
  a thin tick.
- **Group by ambisonic input** gives each input a row of 16 bars, introduced by
  its number.

- **Width**: 8 HP
- **In**: AMB 1-3, LEVEL CV 1-3 — **Out**: AMB
- **Knobs**: LEVEL per input (0 to 1x, default 1x), each with a CV input and a
  trim (0 to 100%, default 100%)

### SP4T XFade

```{image} images/modules/SP4TXFade.svg
:alt: SP4T XFade
:class: module-panel
```

*Crossfades between two sound fields.*

A crossfader mixing two input ambisonic sound fields A and B. **MIX** runs from
A alone, fully left, to B alone, fully right.

The mixer fades each of the ambisonic channels within the A and B signals by
the exact same amount (according to **MIX**) so the spatial directions encoded
in each of the ambisonic signals stay consistent. If A and B have different
ambisonic orders, the order of the output **AMB** is the higher order of the
two.

The **MIX** CV input accepts both unipolar and bipolar CV and the trim knob is
an attenuverter:

- Full scale unipolar CV signal (0 to +10 V), main knob full left (or full
  right) and trim knob full right (or full left): fading goes from full A to B
  (or from full B to A)
- ±5 V CV signal, main knob at centre and trim knob wide open: moves the mix
  from the centre to either end.

The switch on the panel allows choosing the crossfade curve between equal
power and linear.

- **Width**: 4 HP
- **In**: AMB A, AMB B, MIX CV — **Out**: AMB
- **Knob**: MIX (A to B), with a CV input and an attenuverter
- **Switch**: equal power / linear

### SP4T Gain

```{image} images/modules/SP4TGain.svg
:alt: SP4T Gain
:class: module-panel
```

*A gain per ambisonic channel.*

The 16 ambisonic channels (up to 3rd order) are laid out as a grid from top-left to
bottom-right (ACN order), each with its own gain.

This module is mostly for convenience and for experimentation. Changing single
channels is not a spatially meaningful operation in general.

- **Width**: 10 HP
- **In**: AMB, one CV per channel — **Out**: AMB
- **Knobs**: 16 gains (0–2x). Each CV input is normalled to 5 V, so the gain is
  the knob's own with nothing patched

### SP4T Mute

```{image} images/modules/SP4TMute.svg
:alt: SP4T Mute
:class: module-panel
```

*A mute per ambisonic channel.*

The same grid as [Gain](#sp4t-gain), with one button per channel instead (muting
fades very quickly, avoiding clicks).

The switch selects the behaviour of the buttons and CV inputs: MOM
(momentary / gate) or LATCH (latching / trigger, the default).

This module is mostly for convenience and for experimentation. Changing single
channels is not a spatially meaningful operation in general.

- **Width**: 10 HP
- **In**: AMB, one gate/trigger CV per channel — **Out**: AMB
- **Buttons**: 16 mutes

### SP4T Split Insert

```{image} images/modules/SP4TSplitInsert.svg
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

- **Width**: 10 HP
- **In**: AMB, two returns — **Out**: AMB, two sends
- **Knobs** per loop: PRE gain (0–2x, with a CV input), POST gain (0–2x),
  DELAY (0–4096 samples)
- **Knob**: DRY/WET, with a CV input and an attenuverter

### SP4T Split

```{image} images/modules/SP4TSplit.svg
:alt: SP4T Split
:class: module-panel
```

*Splits an ambisonic signal into its separate channels.*

Equivalent to VCV's [Split](https://library.vcvrack.com/Fundamental/Split), with
a panel laid out for ambisonics: the 16 ACN channels as a grid, from top-left to
bottom-right. The output channels that are not covered by the input signal
(order 1 or 2) stay at 0 V.

- **Width**: 6 HP
- **In**: AMB — **Out**: 16 single channels

### SP4T Merge

```{image} images/modules/SP4TMerge.svg
:alt: SP4T Merge
:class: module-panel
```

*Builds an ambisonic signal from separate channels.*

The counterpart of [Split](#sp4t-split), equivalent to VCV's
[Merge](https://library.vcvrack.com/Fundamental/Merge) with an ambisonic panel.
The switch sets the order of the output (1, 2, 3). Inputs with nothing patched
are 0 V and inputs beyond the chosen order are ignored.

- **Width**: 6 HP
- **In**: 16 single channels — **Out**: AMB

### SP4T Smear

```{image} images/modules/SP4TSmear.svg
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

- **Width**: 4 HP
- **In**: polyphonic, AMOUNT CV — **Out**: polyphonic
- **Knob**: AMOUNT (0–1, default 0.5), with a CV input and a trim

### SP4T Blank

```{image} images/modules/SP4TBlank.svg
:alt: SP4T Blank
:class: module-panel
```

*Fills a gap in the rack.*

No audio, no CV: a panel in the colours of the other SP4T modules, with the
brand name standing on end in the middle of it. Drag either edge to make it
wider or narrower, as on VCV's own blank panel. The width is saved with the
patch.

- **Width**: 6 HP when placed, from 1 HP upwards by dragging an edge (the name
is left out below 2 HP, where it no longer fits)
