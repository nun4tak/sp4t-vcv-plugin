# SP4T Spin

```{image} ../images/modules_exported/SP4T-Spin.png
:alt: SP4T Spin
:class: module-panel
```

*Spins the angles of the other modules.*

This convenient module can infinitely turn the angle parameters (azimuth,
elevation and/or rotation angles) of other SP4T modules. It packs a lot of
features into a small panel:

- Map up to four target SP4T angle parameters without patching (each mapped
  target may spin in either the forward or reverse direction, at 1x frequency or
  at a faster/slower frequency ratio), or patch directly via the **OUT** phase
  CV.
- Continuous or stepped spinning.
- Free or synced spinning (the latter using either Spin's internal clock or a
  patched external one).
- Spin acceleration / deceleration.
- Modulate or alternate the spinning direction (forward or reverse).

## Parameter mapping

Mapping this module to a target angle parameter is done via the context menu.

You can assign a target parameter among the ones below by clicking on the
**Learn** entry of one of the the four **Map** submenus: the slot LED on the
panel blinks blue until a target angle knob is clicked, which turns the LED
green (mapped). To un-assign the target, simply click on the **Unmap** entry or
on **Unmap all**.

Each map slot also has a **Frequency**, from `/8` to `x8` of the spin (`x1` by
default), and a **Reverse** setting. Slots on different frequencies stay in
phase with one another, so the target angles do not drift apart.

```{admonition} Only one mapping per parameter
:class: note, dropdown

This module is reusing Rack's own parameter mapping logic, which allows only one
mapping per parameter: a target angle parameter mapped here cannot be mapped by
MIDI-Map (or µMAP, PatchMaster, and the like) at the same time.
```

Spin adds an offset to a mapped angle, exactly where the CV of that angle is
added, i.e., before the direction switch or sign option of its module. The knob
of the target angle keeps working and sets where the revolution starts: phase 0
is the knob position, plus its own CV.

### Spinnable angles

| Module | Angles |
|---|---|
| [Rotate](rotate.md) | yaw, pitch, roll |
| [Stereo In](stereo-in.md) | azimuth, elevation |
| [Source4 In](source4-in.md) | source 1–4 azimuth and elevation |
| [Focus](focus.md) | azimuth, elevation |
| [Probe](probe.md) | azimuth, elevation |

## Spinning frequency and acceleration

The **FREQ** knob sets the spinning frequency of the mapped angle parameters and
also sets the frequency of the unipolar **OUT** phase CV. It is bidirectional:
the centre is stopped, with a small dead zone around it, turning right spins
forward and turning left spins in reverse, faster toward the ends.

Depending on the free vs. synced spin mode, a rate or a ratio can also be typed
into the knob's own context menu (`2.5 Hz`, `250 mHz`, `10 s`, `x2`, `/4`, a
leading `-` or `reverse`, `stop`). The current frequency is shown on the panel
screen.

The **FREQ** CV input can be used to speed up and down, stop and reverse the
spin: with the attenuverter wide open, ±5 V covers the whole travel of the knob.

Two frequency ranges are available via the context menu for the free spin mode:

- **fast** (the default), 10 seconds to 2.5 milliseconds per revolution.
- **slow**, 4 minutes to 40 milliseconds per revolution.

The **ACC** knob on the panel can be used to vary the spinning speed within the
revolution without changing its frequency: turned up, the spin is slowest where
the revolution starts — the knob position of the mapped angles — and fastest
half a turn away; turned down, it is the other way round.

Three acceleration curves are available via the context menu:

- `sine` (default): the speed never jumps, not even from one revolution to the
  next.
- `linear`: raises the speed steadily from the start of the revolution to its
  end.
- `power`: crowds the revolution toward one end, the most extreme of the three.

## Free vs. synced spinning

With **SYNC** off (free spin mode), **FREQ** defines a rate in Hz.

With **SYNC** on (synced spin mode), **FREQ** picks a ratio of the clock
instead, snapped to one of `/8`, `/6`, `/4`, `/3`, `/2`, `x2/3`, `x1`, `x3/2`,
`x2`, `x3`, `x4`, `x6`, `x8` (i.e., either `/N` beats per revolution or `xN`
revolutions per beat).

The synced spin mode follows the clock patched into **CLK** or Spin's internal
clock when nothing is patched there. The internal clock's BPM and the
external clock PPQN can both be set via the context menu.

Available via the context menu as well, three resync modes define how spinning
re-synchronizes to a change in clock rate:

- **Instant** re-synchronizes immediately, which can make the mapped angles and
  **OUT** CV jump in value.
- **Slewed (fast)**, the default, re-synchronizes within one **FREQ** pattern
  (i.e., four beats at **FREQ** `/4`, one beat at `x1` and above).
- **Slewed (slow)** re-synchronizes within four **FREQ** patterns.

**RESET** is a trigger in both the free and synced spin modes (it also works
while the spin is stopped). It takes the phase back to 0, i.e., the mapped
angles back to their knob positions, and restarts the clock division, the
internal clock included.

## Continuous vs. stepped spinning

With **STEP** off (continuous spin mode), the mapped angle parameters and the
**OUT** phase CV are modulated continuously (the latter CV sweeps on its 0 to
+10 V range).

With **STEP** on (stepped spin mode), the mapped angle parameters and the
**OUT** phase CV both jump through successive offsets corresponding to even
divisions of a revolution set by **DIV** (2, 3, 4, 6, 8 — the default — 12, 16,
24 or 32).

## Technical specifications

- **Width**: 4 HP
- **Inputs**:
  - CLK, RESET (clock and reset triggers)
  - CV: FREQ (bipolar)
- **Outputs**:
  - CV: OUT (unipolar, a 0 to 10 V ramp)
- **Parameters**:
  - FREQ knob, with an attenuverter
  - ACC (−1 to 1, default 0) and DIV (2 to 32 divisions, default 8) knobs
  - SYNC and STEP buttons, each lit while it is on
  - RESET button
- **LEDs**:
  - one per map slot, under FREQ — off unmapped, blinking blue while learning,
    green once mapped, and off again while the module it points at is not in
    the patch
- **Context menu**:
  - Map slots: learn, unmap, and a frequency and direction of its own per slot
  - Unmap all
  - Frequency range (`slow`, 4 min to 40 ms per revolution, `fast`, 10 s to
    2.5 ms — the default)
  - Resync mode (`instant`, `slewed (fast)` — the default, `slewed (slow)`)
  - External clock PPQN (1, a tick a beat — the default, 2, 4, 8, 12, 24)
  - Acceleration curve (`sine` — the default, `linear`, `power`)
  - Internal clock (20 to 300 BPM, 120 BPM by default)
