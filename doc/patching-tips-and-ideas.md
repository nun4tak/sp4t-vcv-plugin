# Patching Tips and Ideas

This page will collect patch ideas and practical tips for the SP4T modules: ways
of combining them that are worth knowing, and starting points to build on.

Contributions are very much appreciated: feel free to share a patch, a tip or a
question in the [issue
tracker](https://github.com/nun4tak/sp4t-vcv-plugin/issues) or in the SP4T
plugin
[development](https://community.vcvrack.com/t/nun4tak-sp4t-development/26247)
thread of the VCV Community forum.

```{admonition} Cable colour convention
:class: note, dropdown

The following colours are used in all the patches below depending on the signal
carried by a cable:

- yellow: CV/oct signal
- green: CV signal
- red: "regular" audio signal
- blue: ambisonic signal (polyphonic cable)
```

## First patches

Basic patches to get familiar with Ambisonics.

### Single source panning, stereo decoding

The goal of the simple patches below is to explore how each of the
ambisonic stereo decoder modules behaves.

A single "mono" source (VCO) is patched to [Stereo In](modules/stereo-in.md),
panned by modulating **AZ** (azimuth angle) using [Spin](modules/spin.md) (any
LFO ramp patched to **AZ**'s CV input -- moving the attenuverter away from its
default position -- would do the job too). The ambisonic sound field is then
decoded using either [Stereo Out](modules/stereo-out.md), [XY-MS
Out](modules/xy-ms-out.md), [UHJ Out](modules/uhj-out.md) or [Ears
Out](modules/ears-out.md).

```{dropdown} Stereo Out decoder
![patch: single source panning with Stereo Out](images/patches/first-patches-panning-stereo-out.png){.patch-screenshot}

{download}`Download the patch file <vcv-patches/first-patches-panning-stereo-out.vcv>`

Stereo Out is a basic decoder. Even if the two virtual speakers are in the
front, you can still hear the source when it is panned to the rear left and
rear right sides (the virtual beams used here to decode the ambisonic signal
have secondary lobes -- leaks). Also try modulating **SPREAD**.

Stereo Out by default decodes the 1st order ambisonic signal, so changing the
output order on Stereo In has no effect on the decoded stereo signal.

By setting the encoded signal to 3rd order and the decoder order to "auto",
you should hear a more pronounced panning effect, i.e., bigger "waves" as
the source spins on the horizontal XY plane (narrower beams also have several
small secondary lobes, producing more small "ripples" in the rear
hemisphere than with 1st order settings).
```

```{dropdown} XY-MS Out decoder
![patch: single source panning with XY-MS Out](images/patches/first-patches-panning-xy-out.png){.patch-screenshot}

{download}`Download the patch file <vcv-patches/first-patches-panning-xy-out.vcv>`

XY-MS Out's **PATTERN** and **SPREAD** parameters, combined together, can
decode the same ambisonic signal into a wide range of stereo images. Try
different settings and hear what it does on the decoded stereo signal.

XY-MS Out decodes the 1st order ambisonic signal, so changing the
output order on Stereo In has no effect on the decoded stereo signal.
```

```{dropdown} UHJ Out decoder
![patch: single source panning with UHJ Out](images/patches/first-patches-panning-uhj-out.png){.patch-screenshot}

{download}`Download the patch file <vcv-patches/first-patches-panning-uhj-out.vcv>`

UHJ Out returns a stereo signal where you can hear the front and the rear
hemispheres of the sound field at almost similar levels. The rear side is
indeed folded forward.

UHJ Out decodes the 1st order ambisonic signal, so changing the
output order on Stereo In has no effect on the decoded stereo signal.
```

```{dropdown} Ears Out decoder
![patch: single source panning with Ears Out](images/patches/first-patches-panning-ears-out.png){.patch-screenshot}

{download}`Download the patch file <vcv-patches/first-patches-panning-ears-out.vcv>`

Unlike with the other stereo decoders above, with Ears Out (binaural
decoding) you can hear the difference in coloration when modulating **ELEV**
on Stereo In. Changing the output order also has a noticeable effect.
```

### Rotating multiple noise sources

Multiple ways to rotate several sources (using noise in the examples below).

```{dropdown} Rotating (panning) four noise sources with Source4 In
![patch: rotating four noise sources with Source4 In](images/patches/first-patches-rotate-source4.png){.patch-screenshot}

{download}`Download the patch file <vcv-patches/first-patches-rotate-source4.vcv>`

Four distinct noise sources are panned in different directions using
[Source4 In](modules/source4-in.md), spun with [Spin](modules/spin.md)
and decoded with [Ears Out](modules/ears-out.md). In between, the
[Blur Sharp](modules/blur-sharp.md) module is used to sharpen the spatial
image for a more pronounced rotation effect.

All sources are spinning in the same direction with the same speed.
Instead of patching Spin's **OUT** to Source4 In's **AZ** input CV
(normalled), try assigning Spin's map slots to each input **AZ** angle of
Source4, with different frequencies and directions.

Also try changing the order of the ambisonic signal encoded with Source4 In
and hear how it blurs (low order) or sharpens (high order) the spatial image.
```

```{dropdown} Panning four noise sources and rotating the whole sound field
![patch: panning four noise sources and rotating the whole sound field](images/patches/first-patches-rotate-rotate.png){.patch-screenshot}

{download}`Download the patch file <vcv-patches/first-patches-rotate-rotate.vcv>`

Like in the patch example above, four distinct noise sources are panned in
different directions using [Source4 In](modules/source4-in.md). Here those
directions are fixed, and instead the whole sound field is rotated in all
three dimensions with [Spin](modules/spin.md) (via parameter mapping) and
[Rotate](modules/rotate.md).

The speed of rotation is different in each dimension. Even when decoded
to stereo (here using [Ears Out](modules/ears-out.md) but you can try with
other stereo decoders), it creates rich and interesting movement. This
patch sounds a bit like an organic shaker (the "organic" touch is also added
via Spin's **ACC**)...
```

```{dropdown} Rotating two identical (correlated) noise sources, opposite to each other
![patch: rotating two correlated noise sources](images/patches/first-patches-rotate-correlated.png){.patch-screenshot}

{download}`Download the patch file <vcv-patches/first-patches-rotate-correlated.vcv>`

The same noise source is duplicated then patched to
[Smear](modules/smear.md), both sources are panned opposite to each other
on the XY plane using [Source4 In](modules/source4-in.md), spun with
[Spin](modules/spin.md) and finally decoded with
[XY-MS Out](modules/xy-ms-out.md).

When Smear's **AMOUNT** is set to zero, the two sources passed to the
Source4 In encoder are the same (perfectly correlated). Even if those
sources are moving, you don't hear any movement. Try turning XY-MS Out's
**PATTERN** full right (two figure-8 patterns in XY mode) and you don't hear
anything. This is because the sources are panned such that they cancel each
other. Try dialling in Smear's **AMOUNT**, and you start hearing something
again, because the two sources are now decorrelated.
```

## Going further

### Directional third-party effects

Examples of creative patching that combine SP4T ambisonic modules with
third-party modules working with mono or stereo audio.

Directional, arbitrary effects are achieved typically by decoding or extracting
"directional" channels from an ambisonic signal (i.e., extracting regular audio
channels each pointing in a direction, not extracting spherical harmonic
channels from the ambisonic signal), processing those channels with any module
working with regular audio, and finally re-encoding them back into an ambisonic
signal.

```{dropdown} Decoding/encoding round-trip with effects inserted in between
![patch: Decoding/encoding round-trip with effects inserted in between](images/patches/going-further-directional-fx-delays.png){.patch-screenshot-6u}

{download}`Download the patch file <vcv-patches/going-further-directional-fx-delays.vcv>`

A single VCO source is encoded as a sound field with [Stereo
In](modules/stereo-in.md), panned by [Spin](modules/spin.md) patched into its
**AZ** CV input (and into the VCO's **PWM** input as well, for a bit of
timbral movement).

The sound field then goes through a decoding/encoding round-trip with the
[Channels Out](modules/channels-out.md) and [Channels
In](modules/channels-in.md) twin modules, using the "Quad" layout preset
(quadraphonic channels). In between, only two of the four channels go through a
delay each, tuned slightly differently. The two other channels are used to
modulate the time of the two delay effects, so only two directions of the
Quad layout (front-left and rear-right) come back into the re-encoded field,
which is finally decoded with [UHJ Out](modules/uhj-out.md).
```

```{dropdown} Replacing a direction by another source
![patch: Replacing a direction by another source](images/patches/going-further-directional-fx-focus.png){.patch-screenshot-6u}

{download}`Download the patch file <vcv-patches/going-further-directional-fx-focus.vcv>`

A single source (VCO) is panned, i.e., encoded as a sound field, which is then
filtered (spatial band-reject) at one "replacement" direction, where an
alternative source (another VCO) is encoded instead.

- The original VCO source is encoded with [Source4 In](modules/source4-in.md)
  into field *A*; the source is set in motion by [Spin](modules/spin.md)
  patched into Source4 In's **AZ** CV input.
- Sound field *A* is filtered with [Focus](modules/focus.md) at the
  "replacement" direction, in **CUT** mode, which lowers the level of any sound
  coming from that direction.
- Sound field *A* is also patched into [Probe](modules/probe.md), steered
  towards the "replacement" direction; Probe's **ON AXIS** CV output is patched
  into Focus's **LEVEL** CV input to enhance the ducking effect when the
  original source crosses the "replacement" direction, and to clean up the
  beam's side and rear lobes the rest of the time.
- A second VCO source is encoded with another Source4 In instance into field
  *B*; this source is oriented in the "replacement" direction, and Probe's
  **ON AXIS** is also patched into a VCA between the VCO and Source4 In for a
  cleaner source replacement effect.
- Both fields *A* and *B* are summed together with [Mix3](modules/mix3.md) so
  they sound like one field with the direction replaced by the second source;
  the result is then decoded using [XY-MS Out](modules/xy-ms-out.md).

To give a bit more movement:

- Focus's **BEAM** output is patched into the **FM** input of both VCOs, so
  there is some FM modulation going on when the original source is in the
  vicinity of the "replacement" direction (the modulation being the part of
  sound field *A* extracted at that direction before it is filtered out).
- The "replacement" direction is itself modulated by another instance of Spin,
  mapped to the **AZ** (azimuth) parameter of Focus, Probe and the second
  Source4 In instance.

Try turning the **FREQ** knob of either instance of Spin. Also try turning
Probe's **Q** knob.
```

