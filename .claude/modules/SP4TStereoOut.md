# SP4TStereoOut Module

## Description

A basic stereo speakers Ambisonic decoder.

The module takes an ambisonic input signal (polyphonic cable) and decodes it
into two left/right stereo (virtual) speaker channels. The speakers are
positioned at the front hemisphere in the X-Y axis plan (no elevation), each
with an angle between the speaker and the X axis given by the "spread"
parameter. The latter ranges from 0 degrees ("mono" setting where left/right
outputs are equivalent) to 90 degrees (hard left/right panning).

"Spread" also has a CV input with a dedicated attenuator (trim knob).

This decoder is CPU-efficient but only provides basic spatial decoding. It even
has a "crude" mode, almost CPU-free, that uses only the two first input ACN
ambisonic channels W,Y and ignores all the other channels (i.e., this is
"mid-side" decoding). When listening with headphones, use "Ears Out" (binaural
decoder, more CPU-expensive).

## Specifications

- Width: 4 HP
- 1 Knob
  - spread (0 to 90 degrees, default 45 degrees)
- 1 small knob (trim): CV attenuator for spread
- 1 CV jack inputs:
  - spread (unipolar)
- 1 AMB Ambisonic jack input (polyphonic) 
- 2 audio jack outputs:
  - L (left)
  - R (right)
- 2 LEDs in the speaker drawings
- 3 right-click menu options:
  - decoding order: auto (the order of the input), 1st (the default: what a
    pair of speakers carries, as Channels Out clamps a two-speaker layout),
    1st (Mid/Side), which reads W and Y alone. The default moved to 1st on
    2026-12-04: auto at 3rd order is a striking effect but a surprising first
    impression of the plugin, so it is asked for rather than given. The labels
    follow the ORDER names of Beams Out. A parameter rather than a pair of flags
    (2026-12-04): the two it replaces could be set together, where crude mode
    simply won, and a list of three is the idiom of the ORDER parameters of
    Beams Out and Focus. Randomization disabled on it. Mid/Side is the "crude
    mode" of earlier versions, whose JSON flag is read on load and mapped onto
    this parameter: present and false it means auto, i.e. the behaviour that
    patch had, which is also how a patch predating the new default keeps it.
    An old patch carries no value for the parameter, so the two cannot
    disagree whichever Rack restores first.
  - max-rE weighting (default: enabled, 2026-12-04, the weighting having been
    wired in before that), as on Channels Out and Ears Out
  - diffuse-field level compensation (default: enabled, 2026-12-04)

  The last two are not in force in Mid/Side, whose matrix is fixed and has no
  order to depend on: both items then read as off and say "not in Mid/Side",
  keeping their setting for the other two decoding orders, as the truncation
  EQ item of Ears Out does.

## Panel design

The design of the panel is done in the SP4TStereoOut SVG files.

## Implementation

When the crude mode is enabled, the L,R stereo outputs are computed trivially
from the two first input ambisonic channels W,Y and the spread angle using these
formulas:

L = 0.5 * (W + sin(spread) * Y)
R = 0.5 * (W − sin(spread) * Y)

When the crude mode is disabled, use a 3D-aware decoding technique that works
with all input ambisonic channels (FOA or HOA). Look at the SAF example
`ambi_dec`, although ideally here we want a simpler version of the algorithm,
purely time-dependent (no frequency-dependent), CPU-efficient, with reasonable
accuracy for the simple virtual speaker settings here. One matrix-product with
coefficients pre-computed for the current value set for "spread" should ideally
be enough.

This is implemented by the reusable `sp4t::AmbiStereoDecoder`
(`src/AmbiStereoDecoder.hpp`), which decodes one sample with a 2 x (order+1)^2
matrix product. The matrix is a sampling Ambisonic decoder (SAD) with max-rE
weighting (SAF's `getLoudspeakerDecoderMtx()` for `LOUDSPEAKER_DECODER_SAD`),
i.e., one hyper-cardioid beam per virtual speaker, recomputed without
allocating whenever the spread, the order or the mode changes. Its scaling
differs from SAF's: the matrix is normalized so that a source at a speaker
direction decodes at unity gain into that speaker, which keeps the output level
bounded whatever the order. Since the beams get sharper with the order, a source
between the two speakers is quieter at higher orders; this is preferred over a
normalization that would keep the level constant across orders at the price of
decoding some sources above the input amplitude. SAF's own scaling targets a
real speaker array fed at line level rather than Rack's +/- 5 V convention: it
leaves a gain of sqrt(4*pi)/2 on the W channel alone, and the on-axis gain of a
beam grows with the order (4.83, 9.42 and 15.54 for order 1, 2 and 3), so the
matrix here is SAF's divided by that on-axis gain, a constant per order that
does not depend on the spread.

Crude mode uses the same matrix product, restricted to the W and Y channels. In
both modes the gains are linearly interpolated over 32 samples, which avoids
zipper noise when the spread is modulated.

The Ambisonic order of the input signal is given by the number of channels of
the polyphonic cable (4, 9 or 16).

### Order and level (2026-12-04)

The matrix is normalised to unity in a speaker's own direction, which pins the
level of a source sitting there and lets everything else fall as the beams
sharpen: measured, a 3rd-order field came out 5.6 dB quieter than the same
field at 1st. Every other decoder of the plugin normalises the average over the
sphere instead (Channels Out does it numerically over a t-design, as ambi_dec
does), so the diffuse level holds and a source at a speaker rises with the
order.

Level compensation brings this module onto that convention: the gains are
scaled by the ratio of the first-order diffuse-field gain to the one in force,
computed from the gains themselves by

    diffuse gain = sqrt(sum_j g_j^2 / (2 n_j + 1))

which is the closed form of the average `ambi_dec` fires plane waves to get
(checked against simulation to 0.05 dB). First order is the anchor, so it is
exactly unchanged and 2nd and 3rd come up by 3.2 and 5.6 dB; a source at a
speaker direction then exceeds unity by as much. Benoit chose that anchoring
over the alternatives (anchor at 3rd order, which would drop every existing
1st-order patch by 5.6 dB, or split the difference): a hot signal is easier to
tame than a weak one in a modular rack, and panned point sources encoded at 3rd
order decoded to stereo is the most common use of the plugin. Crude mode is
never compensated, decoding from W and Y whatever the order.

The decoding order is the input's, which no other decoder of the plugin does
with two outputs -- `AmbiSpeakerDecoder` clamps a two-speaker layout to 1st
order, that being what a pair carries. Keeping it is deliberate: the sharp
panning is a sound-design tool and part of why this module exists next to
Channels Out with a Stereo layout (that, and a CV-controllable spread). At
spread 30 degrees, the L/R balance of a source 30 degrees off centre is 3.3 dB
at 1st order and 19.1 dB at 3rd. It peaks at 28.8 dB around 45 degrees and
falls back to 11.6 dB at 90, the side lobes of the sharp pattern letting the
far channel back in, so the pan law is not monotonic above 1st order.

The compensation is anchored on the first-order max-rE beam whatever the
weighting in force, so it holds the diffuse level across the max-rE toggle as
well as across the order: measured, -5.7 dB in all eight combinations of order,
weighting and compensation... with the compensation on, against -5.7 to
-12.1 dB without it. Switching the weighting then changes the image alone.
Without max-rE the main lobe is sharper (22.6 dB of separation at 30 degrees at
3rd order, against 19.1) and the rear lobes much louder: a source at 135
degrees to the left comes out 18.6 dB louder on the right at 1st order, which
is what the weighting exists to tame.

The menu option clamps the decoder to 1st order for the realistic rendering.
Feeding it the first four channels of a higher-order signal is exactly the
first-order signal (ACN/SN3D), so it measures identical to a 1st-order input:
same pan law, same level.

The two LEDs should emit blue light (same color than for AMB jack ports and SP4T
titles, from the ayu theme) for the audio-rate L,R output signals. Like VCV Viz
module (https://vcvrack.com/Free#Viz) emits yellow light for audio-rate signals.
