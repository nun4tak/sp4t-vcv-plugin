# SP4TXFade Module

## Description

Ambisonic crossfader.

Crossfades between two input ambisonic signals, A and B. The MIX control goes
from A only (full left) to B only (full right). Two crossfading curves can be
selected: equal-power or linear.

## Specifications

- Width: 4 HP
- 2 AMB Ambisonic jack inputs (polyphonic): A and B
- 1 AMB Ambisonic jack output (polyphonic)
- 1 large knob: mix (0 = A only to 1 = B only, default 0.5)
  - 1 CV input + 1 small knob (trim): CV attenuverter (-1 to +1, default 0)
- 1 switch: crossfader curve (top: equal-power, bottom: linear), default:
  equal-power

C++ names, after the components of the panel SVG files:

- params: `MIX_PARAM`, `MIX_CV_PARAM`, `CURVE_SWITCH_PARAM`
- inputs: `AMBI_A_INPUT`, `AMBI_B_INPUT`, `MIX_CV_INPUT`
- outputs: `AMBI_OUTPUT`

## Panel design

The design of the panel is done in the SP4TXFade SVG files. The prototype is
`res/proto/SP4TXFadeTest01.svg`.

Same width and overall arrangement as the Blur Sharp panel. Positions in mm
(component centres):

- MIX large knob: (10.16, 31.99), same as Blur Sharp's AMOUNT knob, with the
  "MIX" label above it
- MIX CV trim: (10.16, 50.422), MIX CV input: (10.16, 60.901), same as Blur
  Sharp's AMOUNT trim and CV input
- "A" and "B" labels at the lower left and lower right of the MIX knob, where
  Blur Sharp has its blur and sharp dots. Each one is aligned with the column
  of its input jack (x = 5.745 / 14.574)
- curve switch (`SP4TSwitchTwo`): (12.34, 73.0), below the MIX CV input. Its two
  positions are labelled with small curve icons on its left, drawn like the
  ones of the Flip panel: equal-power (two crossing cosine/sine curves) for the
  top position, linear (two crossing straight lines) for the bottom one. A is
  drawn in grey and B in dark, like Flip's dry and wet.
- A and B ambisonic inputs: (5.745, 93.0) and (14.574, 93.0), labelled "AMB"
- ambisonic output: (14.574, 114.0), labelled "AMB", same position and darker
  background as Blur Sharp's output. The bottom-left slot stays empty.
- Two parallel lines join the "A" and "B" labels to the "AMB" labels of their
  input jacks. Each line starts a little below its letter, angles outward to
  the panel edge (x = 2.6 / 17.72), runs down, then angles back in, stopping a
  little above the "AMB" label. The lines keep clear of the trim, the CV jack
  and the switch.

## Implementation

The Ambisonic order of each input signal is given by the number of channels of
its polyphonic cable (4, 9 or 16).

Mix position, read at control rate (as in Blur Sharp, every 16 samples):

  x = clamp(MIX + MIX_CV_ATT · V_cv / 10, 0, 1)

This is the same scaling as the Dry/Wet CV of the Flip and Focus modules: with
the attenuverter wide open, ±5 V moves the mix from the centre to either end,
and 0–10 V sweeps from A to B when the knob is fully left.

Crossfade gains, one for each input, shared by all its channels:

- equal-power (default): g_A = cos(π x / 2), g_B = sin(π x / 2). The two gains
  cross at -3 dB, which keeps the power constant for uncorrelated signals.
- linear: g_A = 1 − x, g_B = x. The two gains cross at -6 dB, which keeps the
  level constant for correlated (similar) signals.

Both curves are at unity gain at their ends (A only at x = 0, B only at x = 1).
Use the same curve formulas as the Flip module.

The output is:

  out[n] = g_A · A[n] + g_B · B[n]

Notes:

- Equal-power is the default for consistency with Flip, and because a general
  crossfader more often mixes unrelated signals. With highly correlated A and B
  (e.g., the same sound field before and after an effect), it gives a +3 dB bump
  at the centre; linear avoids that. The switch is there for this case.
- **Mixed orders:** the output has the larger channel count of the two inputs.
  The lower-order input is padded with zeros: with ACN/SN3D, the lower-order
  channels are a subset of the higher-order ones, so this is the correct mix.
- **Unpatched input:** an unpatched input is treated as silence, so the module
  fades from or to nothing. Only when neither input is patched (or the output is
  unpatched) does the module go idle.
- **Idle with the output patched:** the output must then be silent, not hold the
  last voltages it was sent. The control-rate update keeps running while idle
  and sets the output to 0 channels (Rack zeroes a port's voltages when its
  channel count drops), as Blur Sharp does; only the per-sample processing is
  skipped. The gains jump to their targets on entering idle, so the module
  starts from the right gains when it is patched again.
- **Smoothing:** compute the gain targets at control rate and ramp the gains
  over 5 ms, like Blur Sharp, to avoid zipper noise when MIX moves or the curve
  is switched.
- **Bypass:** `configBypass(AMBI_A_INPUT, AMBI_OUTPUT)`.
- Register the module with slug `SP4T-XFade` and name "SP4T XFade" (description
  "Ambisonic Crossfader"), and add it to the documentation (a page of its own in
  `doc/modules/`, a card in `doc/modules/index.md`, re-running
  `doc/make_screenshots.py`).
