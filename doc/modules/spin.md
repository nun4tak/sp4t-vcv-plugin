# SP4T Spin

```{image} ../images/modules_exported/SP4T-Spin.png
:alt: SP4T Spin
:class: module-panel
```

*Spins the angles of the other modules.*

Spin makes one or more angles of other SP4T modules turn continuously, like a
ramp LFO patched to their CV inputs would, but without cables and without
taking those CV inputs: up to four angle parameters are mapped to Spin from its
right-click menu, wherever the modules sit in the rack. Spin is not an
expander, and the modules it turns need not be next to it.

Spin adds an offset to the angles it is mapped to. The knob of a mapped angle
keeps working as usual and sets where the spin starts: phase 0 of a revolution
is the angle of the knob, plus its own CV if it has one. Unmapping the angle,
or removing Spin, takes it back to the knob.

Mapping an angle does what patching OUT into its CV input with the
attenuverter wide open would: the offset joins the angle exactly where its CV
does, so it goes through the direction switch or sign option of its module —
Rotate's `+`/`-`, the azimuth convention of Stereo In, Focus and Probe,
Source4 In's *Flip azimuth sign* — just as the CV does. The one difference is
at the poles, below.

All four slots follow the same phase, so mapping the azimuths of several
sources — the four sources of Source4 In, say — turns them together and keeps
their positions relative to each other. A slot can be given a ratio of that
phase and a direction of its own (below), which keeps the angles related but
no longer identical; for speeds that have nothing to do with each other, use
one Spin per speed.

## Mapping

Mapping is only ever done from the right-click menu, never from the panel, so
a stray click cannot remap or unmap a slot. Each of the four **Map** submenus
offers **Learn** — the slot LED blinks blue until an angle knob is touched,
and that angle is mapped — and **Unmap**. Touching anything that is not a
spinnable angle is ignored and the slot keeps waiting; choosing Learn again
cancels. The submenu says what the slot points at, and **Unmap all**, just
below the four of them, clears the lot.

Each slot also carries two settings of its own, for an angle that is not to
follow the others exactly:

- **Frequency**, from `/8` to `x8` of the spin, `x1` by default. A slot on
  `/4` takes four revolutions of the spin to come round once; one on `x2`
  goes round twice in each. They stay in step with one another, meeting at
  the knob position every few revolutions rather than drifting apart.
- **Reverse**, which turns that angle the other way.

A mapped angle carries the green marker Rack draws on a mapped knob, which is
how it is spotted on its own module, and the slot LED is green.

An angle belongs to one slot of one Spin: mapping it somewhere else takes it
away from where it was. This is Rack's own parameter mapping, which allows one
mapping per parameter, so an angle cannot be spun by Spin and mapped by
MIDI-Map (or µMAP, PatchMaster, and the like) at the same time — the newest
mapping wins.

### Spinnable angles

| Module | Angles |
|---|---|
| [Rotate](rotate.md) | yaw, pitch, roll |
| [Stereo In](stereo-in.md) | azimuth, elevation |
| [Source4 In](source4-in.md) | source 1–4 azimuth and elevation |
| [Focus](focus.md) | azimuth, elevation |
| [Probe](probe.md) | azimuth, elevation |

Every one of them turns all the way round and starts again. An azimuth, a yaw
or a roll goes round the horizon; an elevation or a pitch goes round the
meridian, over the pole and on down the far side rather than stopping there as
its CV input makes it. Nothing has to be set for this, and the sound field
crosses the pole without a jump — half a revolution of an elevation is the
same direction as the opposite azimuth, which is what an angle past ±90° means
anyway.

The azimuths and elevations of Channels In, Channels Out and Beams Out are
deliberately not spinnable: they describe fixed layouts of sources, speakers or
beams. Neither is any control that is not an angle — spread, for one: an LFO
patched to its CV input does that job.

## Frequency

**FREQ** is bipolar: the centre is stopped, turning right spins forward and
turning left spins in reverse — the two arrows beside the knob — faster toward
the ends, with a small dead zone around the centre so that stopping is easy to
reach. The CV moves the knob position rather than scaling the rate, so a CV
can take the speed through the centre — stop and reverse — as well as up and
down; with the attenuverter wide open, ±5 V covers the whole travel of the
knob.

A value can be typed into the FREQ knob's own right-click menu rather than
dialled, in whichever terms the knob is working in: `2.5 Hz`, `250 mHz`, a
bare number of hertz, or the time one revolution is to take (`10 s`, `4 min`)
while the spin runs free, and `x2`, `/4`, `x2/3` or `3/2` while SYNC is on —
the nearest ratio of the list is taken. A leading `-`, or the word `reverse`,
turns it the other way, and `0` or `stop` stops it.

One setting in the right-click menu:

- **Frequency range**, which is what FREQ covers while the spin runs free:
  **fast** (the default), 10 seconds to 2.5 milliseconds per revolution, or
  **slow**, 4 minutes to 40 milliseconds. The two overlap widely. The setting
  is greyed out while SYNC is on, where FREQ picks a ratio rather than a
  rate.

**ACC** varies the speed within the revolution instead of holding it
constant, as a sine: turned up, the spin is slowest where the revolution
starts — the knob position of the mapped angles — accelerates to its fastest
half a turn away, and slows back down again; turned down, it is the other way
round, fastest at the knob position and slowest half a turn from it. At either
end of the knob it comes to a momentary stop at its slow point.

The speed never jumps, not even from one revolution to the next, and a
revolution takes the same time whatever ACC is set to — only how that time is
spread over it changes. The start follows the direction of travel, so it reads
the same way in reverse.

The right-click menu offers two other **acceleration curves**. *Linear* climbs
the speed steadily from the start of the revolution to its end instead of
swelling and ebbing, the revolution still taking the same time. *Power*
crowds the revolution toward one end — slowest at the start and fastest at the
end with ACC turned up — which is the most extreme of the three. Both of them
step the speed from the end of one revolution to the start of the next, which
is what the sine avoids.

## Modes, and the clock

Two buttons at the top of the panel, each latching and lit while it is on:
**SYNC**, which hands the timing over to a clock, and **STEP**, which turns
the spin into a sequence of steps. They are independent, so there are four
behaviours between them:

| SYNC | STEP | Spin |
|---|---|---|
| off | off | turns continuously, at the rate FREQ sets |
| on | off | turns continuously, following the clock |
| off | on | turns in steps, at the rate FREQ sets |
| on | on | turns in steps, following the clock |

With SYNC on, FREQ picks a ratio of the clock rather than a rate, snapped to
one of `/8`, `/6`, `/4`, `/3`, `/2`, `x2/3`, `x1`, `x3/2`, `x2`, `x3`, `x4`,
`x6`, `x8` — a division taking that many beats per revolution, a
multiplication that many revolutions per beat.

The phase runs continuously and is pulled back into line at the start of each
pattern — a pattern being the ratio's own cycle, four beats at `/4` and one at
`x1` and above, so a revolution in progress is never cut by the beats in
between. The spin is never moved to get there: it is given a rate that lands
it on a pattern boundary of its own accord, running a few percent fast or slow
until it does, the way a hand nudges a turntable. A revolution is therefore
always travelled whole, which is what a map slot on a divided frequency counts
to know where it is in its own cycle.

**Resync mode** in the right-click menu sets how far the rate may stray from
the clock's own on the way there:

- **Instant** takes the phase straight to the start of the pattern. It is the
  one mode that moves the spin: the mapped angles step, and the revolution in
  progress is cut short.
- **Slewed (fast)**, the default, allows the rate half as much again or half
  as little, which puts any error in step within one pattern. Half a
  revolution out — the worst there is — is a pattern at half or at one and a
  half times the speed, which is heard.
- **Slewed (slow)** allows an eighth, so the speed never strays more than
  12.5% and a large error is given up to four patterns to come back in.

Either slewed mode lands the end of a revolution exactly on the start of a
pattern, and a small error is in step by the next one under both — the
difference between them shows on a large error only. The rate is worked out
afresh at every pattern, so a tempo that moves under it is followed rather
than fought.

The screen under FREQ is what it asks for: the ratio while SYNC is on, the
rate in Hz (or mHz, down to a few thousandths) while it is off, with a leading
`-` when the spin runs in reverse and `STOP` when it is stopped.

With STEP on, what Spin sends out is held at the divisions of a revolution
**DIV** sets, from 2 to 32: the phase runs on underneath and the mapped
angles jump from one division to the next as it crosses them. The divisions
are even round the revolution whatever ACC is set to; what ACC changes is when
the jumps happen. DIV does nothing while STEP is off.

### The clock

SYNC follows the clock patched into **CLK**, and an **internal clock** when
nothing is — a plain tempo, set in beats per minute by the slider at the
bottom of the right-click menu, 120 BPM by default. So SYNC always syncs:
without a cable it is Spin's own tempo that the ratios divide and multiply.

Patching a clock in takes over on its first trigger, which also takes the
phase back to the start. A tempo needs two triggers to be measured, so until
the second one arrives the internal BPM stands in for it — the spin starts
straight away at about the right speed rather than waiting a beat.

Clocks differ in how many pulses they send per beat: one a beat, or 4, 12 or
24 of them (PPQN). **External clock PPQN** in the right-click menu says
which, so that a ratio means the same thing on an external clock as on the
internal one, and so that the stand-in tempo above is right from the first
trigger. It applies to CLK alone; the internal clock is always a tick a
beat.

While SYNC is on, the spin also starts a revolution over rather than carrying
on out of step whenever what it follows changes: as SYNC is switched on, as
the clock cable is patched or unpatched, as FREQ picks another ratio, and as
the pulses per beat change. A synced spin therefore always sets off from the
knob positions and in step with its clock, wherever it was left.

**RESET** is a trigger in every mode, also while the spin is stopped: it takes
the phase back to 0, i.e. the mapped angles back to their knob positions, and
restarts the clock division, the internal clock included. The button beside
the jack does the same by hand.

A transport's own start, stop or reset output patched here is what keeps the
spin with the rest of a piece; there is no run input, since FREQ at its centre
already holds the spin exactly where it is.

**OUT** carries the phase of the spin as a 0 to 10 V ramp — after ACC, and
stepped in STEP, so it is what a map slot left at `x1` receives: it rises when
the spin runs forward and falls when it runs in reverse. Spin also works
with nothing mapped at all, which makes OUT a ramp LFO that can drive anything
else.

## Technical specifications

- **Width**: 4 HP
- **Inputs**:
  - CLK, RESET (clock and reset triggers)
  - CV: FREQ (bipolar)
- **Outputs**:
  - CV: OUT (unipolar)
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
