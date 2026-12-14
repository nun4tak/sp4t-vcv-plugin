# Patching Tips and Ideas

This page will collect patch ideas and practical tips for the SP4T modules: ways
of combining them that are worth knowing, and starting points to build on.

Contributions are very much appreciated: feel free to share a patch, a tip or a
question in the [issue
tracker](https://github.com/nun4tak/sp4t-vcv-plugin/issues) or in the SP4T
plugin
[development](https://community.vcvrack.com/t/nun4tak-sp4t-development/26247)
thread of the VCV Community forum.

## First patches

Basic patches to get familiar with Ambisonics.

### Single source panning, stereo decoding

The goal of the simple patches below is to explore how each of the ambisonic
stereo decoder modules available in the SP4T plugin behaves.

A single "mono" source (VCO) is patched to [Stereo In](modules/stereo-in.md),
panned by modulating **AZ** (azimuth angle) using [Spin](modules/spin.md). The
ambisonic sound field is then decoded using either [Stereo
Out](modules/stereo-out.md), [XY-MS Out](modules/xy-ms-out.md), [UHJ
Out](modules/uhj-out.md) or [Ears Out](modules/ears-out.md).

```{dropdown} Stereo Out decoder
![patch: single source panning with Stereo Out](images/patches/first-patches-panning-stereo-out.png){height=300px}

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
![patch: single source panning with XY-MS Out](images/patches/first-patches-panning-xy-out.png){height=300px}

XY-MS Out's **PATTERN** and **SPREAD** parameters, combined together, can
decode the same ambisonic signal into a wide range of stereo images. Try
different settings and hear what it does on the decoded stereo signal.

XY-MS Out decodes the 1st order ambisonic signal, so changing the
output order on Stereo In has no effect on the decoded stereo signal.
```

```{dropdown} UHJ Out decoder
![patch: single source panning with UHJ Out](images/patches/first-patches-panning-uhj-out.png){height=300px}

UHJ Out returns a stereo signal where you can hear the front and the rear
hemispheres of the sound field at almost similar levels. The rear side is
indeed folded forward.

UHJ Out decodes the 1st order ambisonic signal, so changing the
output order on Stereo In has no effect on the decoded stereo signal.
```

```{dropdown} Ears Out decoder
![patch: single source panning with Ears Out](images/patches/first-patches-panning-ears-out.png){height=300px}

Unlike with the other stereo decoders above, with Ears Out (binaural
decoding) you can hear the difference in coloration when modulating **ELEV**
on Stereo In. Changing the output order also has a noticeable effect.
```
