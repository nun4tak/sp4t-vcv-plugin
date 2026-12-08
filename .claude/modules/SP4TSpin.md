# SP4TSpin Module

## Description

Angle spinner for the SP4T modules.

SPIN makes one or more angles of other SP4T modules turn continuously, like a
ramp LFO patched to their CV inputs would, but without cables and without
taking their CV inputs: up to four angle parameters are mapped to SPIN from its
right-click menu, wherever the modules sit in the rack (SPIN is not an
expander).

SPIN adds an offset to the angles it is mapped to. The knob of a mapped angle
keeps working as usual and sets where the spin starts: phase 0 of a revolution
is the angle of the knob (plus its own CV, if any). Unmapping the angle, or
removing SPIN, takes it back to the knob.

All mapped angles follow the same phase, so mapping the azimuths of several
sources (e.g., the four sources of Source4 In) turns them together, keeping
their positions relative to each other.

Every angle wraps. Elevation-like angles (elevation, pitch) are spun along a
vertical great circle: instead of stopping at a pole as their CV input makes
them, they carry on over it and down the far side. Nothing has to be set, and
nothing has to be done for it either: an elevation past +/-90 degrees is
already the far side of the sphere coming back down, which the trigonometry
the hosts do reads correctly.

The speed of the spin can vary within a revolution (ACC), and the spin can
follow a clock, either continuously (SYNC) or in steps (STEP).

SPIN also works with nothing mapped: its OUT jack is the phase of the spin, a
ramp that can drive anything else.

### Spinnable angles

| Module | Angles |
|---|---|
| Rotate | yaw, pitch, roll |
| Stereo In | azimuth, elevation |
| Source4 In | source 1-4 azimuth and elevation |
| Focus | azimuth, elevation |
| Probe | azimuth, elevation |

Deliberately not spinnable:

- Channels In, Channels Out and Beams Out: their azimuths and elevations
  describe fixed layouts of sources, speakers or beams.
- Spread (Stereo In, Stereo Out, XY-MS Out) and every other non-angle
  parameter: an LFO patched to their CV input does the job.

## Specifications

- Width: 4 HP
- 1 large knob: FREQ
  - bipolar: center is stopped, turning right spins forward and turning left
    spins in reverse, faster toward the ends, which the two arrows either side
    of the knob mark. A small dead zone around the center makes stopping easy
    to reach, by hand or by CV. There is no unipolar mode: the centre-stopped
    knob is good enough on its own.
  - while the spin runs free the knob sets the rate in revolutions per second
    (Hz), over one of two ranges chosen from the right-click menu (see below).
    In SYNC and STEP mode it picks a clock ratio instead (see clock modes).
  - a value typed into the knob's own right-click menu is read in whichever
    terms the knob is working in: "2.5 Hz", "250 mHz", a bare number of hertz
    or the time a revolution takes ("10 s", "4 min") while the spin runs free,
    "x2", "/4", "x2/3" or "3/2" (the nearest of the ratios) while SYNC is on,
    with a leading "-" or the word "reverse" for the other direction and
    "0" or "stop" for stopped. `FreqQuantity::setDisplayValueString()` is what reads
    it; without it Rack would take "2.5 Hz" for a raw parameter value of 2.5
    and peg the knob at its end.
- 1 small knob (trim): CV attenuverter for FREQ
- 1 CV jack input: FREQ (bipolar)
  - the CV moves the knob position rather than scaling the rate, so a CV can
    take the speed through the center (stop and reverse) as well as up and
    down. With the trim fully open, ±5 V covers the whole knob travel.
- 1 small knob: ACC (acceleration, -1 to 1, default 0), no CV
  - 0: constant speed over a revolution
  - positive: the speed swells and ebbs once per revolution, slowest where the
    revolution starts and fastest half a turn away
  - negative: the other way round, fastest at the start and slowest half a
    turn away
  - at either end of the knob the spin comes to a momentary stop at its slow
    point, and it never backs up
  - the speed never steps, not even from one revolution to the next, and the
    time a revolution takes is the same whatever ACC, only how it is spread
    over the revolution changes. "Start" is the knob position of the mapped
    angles, and it follows the direction of travel, so it holds in reverse as
    well.
- 1 small knob: DIV (divisions of a revolution, snapped to 2, 3, 4, 6, 8, 12,
  16, 24, 32, default 8, i.e. the knob at twelve o'clock), no CV. STEP only,
  where it is the number of steps the revolution is sent out in; it does
  nothing while STEP is off.
- 2 latching buttons, lit while they are on (`SP4TLatch`), independent of each
  other, so four behaviours between them:
  - SYNC: the timing comes from a clock rather than from the rate FREQ sets
  - STEP: the spin is sent out in DIV steps rather than continuously
- No screen: a 4 HP panel has no room for one that could be read. The code
  still formats what FREQ asks for (`SP4TSpin::freqText()`: the ratio while
  SYNC is on, the rate in Hz or mHz while it is off, "-" in reverse, "STOP"
  while stopped), for the one-row screen the panel may still find room for --
  between the title and the buttons, or between the buttons and FREQ.
- 4 LEDs: map slots 1 to 4. Green from `ParamHandle::module`, not from its
  `moduleId`: Rack keeps a mapping when the module it points at is removed (an
  undone delete restores it) and only nulls the pointer, so the id would leave
  the LED lit over nothing -- which is what the menu already reads.
  - off: slot unmapped
  - blinking blue (`#59C2FF`): slot waiting for a knob to be touched (learn)
  - green (`#AAD94C`): slot mapped
- 1 CV jack input: CLK (clock, trigger). SYNC follows the internal clock while
  nothing is patched here.
- 1 CV jack input: RESET (trigger): takes the phase back to 0, i.e. the
  mapped angles back to their knob positions. Also restarts the clock
  division and the internal clock.
- 1 button: RESET, beside that jack and linked to it by a short horizontal
  line, doing the same by hand (`SP4TActionButton`: an action with no "on"
  state).
- There is no RUN input. A transport's start, stop or reset output patched
  into RESET is what keeps the spin with the rest of a piece, and FREQ at its
  centre already holds the spin exactly where it is, so a run state would be
  one more thing to see and save for no gain.
- 1 CV jack output: OUT, the phase of the spin as a 0 to 10 V ramp, after ACC
  and after the STEP snap (what the mapped angles receive). Rises when spinning
  forward, falls in reverse.
- Right-click menu:
  - one submenu per map slot (1 to 4), the item saying what the slot points at:
    - Learn: the slot LED blinks blue until a knob is touched; the first
      spinnable angle touched is mapped. Choosing Learn again cancels.
    - Unmap
    - Frequency: what this slot does with the frequency of the spin, from /8
      to x8, x1 by default. A slot on /N takes N revolutions of the spin to
      come round once, one on xN goes round N times in each, and they stay in
      step rather than drifting (a slot's phase is derived from the one the
      spin as a whole is on, not accumulated of its own).
    - Reverse: this angle turns the other way.
    No list of the angles in the patch: with four sources per Source4 In it
    gets long enough to be useless.
  - Unmap all, in a group of its own just below the four map slots
  - Frequency range: SLOW or FAST, default FAST. Disabled (greyed out) while SYNC
    is on, where FREQ picks a ratio rather than a rate.
  - Resync mode: instant (a jump), slewed fast (default) or slewed slow --
    how far the rate may stray from the clock's own while it comes back in
    step, half of it or an eighth, which is one pattern or four at worst
  - External clock PPQN: 1 (default), 2, 4, 8, 12 or 24, for a CLK that
    sends several pulses per beat (PPQN). Disabled while nothing is patched
    into CLK; the internal clock is always a tick a beat.
  - Acceleration curve: sine (default), linear or power
  - Internal clock: a BPM slider, 20 to 300, default 120

Mapping is only done from the right-click menu, never from the panel, so a
stray click cannot remap or unmap a slot.

A given angle can be mapped to one slot of one SPIN only: mapping it again
elsewhere takes it away from where it was. Two SPINs side by side mapped to
different angles (e.g., yaw and roll at unrelated speeds) are the intended way
to combine spins.

## Panel design

The design of the panel is done in the SP4TSpin SVG files (prototype:
`res/proto/SP4TSpinTest01.svg`).

4 HP, two screws on the left, "SP4T" next to the top screw and "SPIN" under
it, the short `\n.tk\` brand next to the bottom screw, as on Smear.

From top to bottom:

- FREQ label and large knob, then the four map slot LEDs (no label, two either
  side of the line that comes down from the knob, 2.6 mm apart within a pair),
  then the line forking to the FREQ CV input on the left and the trim on the
  right
- the screen, as wide as the panel allows
- ACC label and small knob, in the left-hand jack column, with the DIV label
  and small knob beside it in the right-hand one
- SYNC and STEP labels and buttons, one per jack column
- RESET input and its button side by side, on the two jack columns, joined
  by a short horizontal line, with one RESET label centred over the pair
- CLK input in the bottom row, left column, and OUT beside it in the grey
  output block

The three rows between the screen and the output block (ACC/DIV, SYNC/STEP,
RESET) are evenly spaced: about 3.46 mm between the bottom of one row and
the label of the next, which is also the gap from the screen down to the first
of them and from the last of them to the output block.

FREQ is on the vertical center line of the panel; its CV input, ACC, SYNC,
RESET and CLK are on the left-hand jack column and its trim, DIV, STEP, the
RESET button and OUT on the right-hand one.

## Implementation

### Components

One new component in `src/components.hpp`:

- a slot LED: `SP4TSignalLight` with two base colors (blue, green) instead of
  one.

### Mapping

The slots use Rack's `ParamHandle` (`APP->engine->addParamHandle()`), as
VCV MIDI-Map and MindMeld PatchMaster do. It gives for free:

- the colored marker Rack draws on a mapped knob (set to the mapped green),
  which is how a mapped angle is spotted on its module
- a mapping that clears itself when its module is deleted
- one handle per parameter, which enforces "one SPIN slot per angle"

Rack allows only one handle per parameter, so an angle cannot be both spun by
SPIN and mapped by MIDI-Map (or µMAP, PatchMaster, ...): the newest mapping
wins. The manual says so.

Learn watches `APP->scene->rack->touchedParam`, like MIDI-Map, and only
accepts a parameter that its module declares spinnable (see below); touching
anything else is ignored and the slot keeps waiting.

A slot is saved in the patch as module id + parameter id. When a selection
holding both SPIN and its targets is duplicated or imported, the copied
modules get new ids, so the saved ids have to be remapped for the copy to spin
the copied modules rather than the originals. To check: how MIDI-Map and
PatchMaster handle this in Rack 2.

### Host interface

The five host modules implement a small interface shared with SPIN, e.g.
`sp4t::SpinHost` (`src/SpinHost.hpp`):

- the list of their spinnable parameters
- one offset per parameter, in degrees, written by SPIN and read by the host,
  as `std::atomic<float>` (relaxed): SPIN and its targets may be processed by
  different engine threads.

SPIN finds the host through the `ParamHandle` (`handle->module`,
`dynamic_cast` to `SpinHost`), writes the offset every sample, and writes 0
when the slot is unmapped or SPIN is removed (`onRemove()`).

The host adds the offset exactly where it adds the CV of that angle (e.g.,
`SP4TRotate::getAngle()`): after the clamp that holds the knob and the CV to
the travel of the knob, and *before* the direction switch or sign option, if
there is one. Mapping an angle then does what patching SPIN's OUT into its CV
input with the attenuverter wide open does -- which is the behaviour to match,
and the thing getting it wrong is most visible on.

Past that the angle is simply left to run:

- (azimuth, elevation) and (azimuth + 180, 180 - elevation) are the same
  direction, and (yaw, pitch, roll) and (yaw + 180, 180 - pitch, roll + 180)
  the same rotation, so an elevation or a pitch past +/-90 degrees already
  means the far side, and the trigonometry the hosts already do travels the
  meridian by itself.
- Bringing the angle back into [-90, 90] (azimuth + 180, 180 - e) would be the
  same direction but not the same movement: the stereo pair of Stereo In would
  swap its two sides as it crossed the pole.
- `AmbiRotator` therefore wraps its pitch rather than clamping it, and
  `SP4TRotate` is what holds the knob and its CV to +/-90 instead.

A jump of the offset (RESET, a STEP step) is smoothed by the host like any
other change of angle: Rotate interpolates its matrix over each block. To
check before release: that Stereo In, Source4 In, Focus and Probe interpolate
their encoder or beam gains the same way, so jumps do not click.

### Phase, frequency and acceleration

- One phase accumulator `p` in [0, 1) per SPIN, advanced every sample by
  `rate * sampleTime` (signed), wrapped.
- FREQ position `x = clamp(knob + trim * cv / 5, -1, 1)`, then a dead zone
  at 0.
- Free-running rate: exponential in `|x|` over the selected range, sign of `x`.
  Ranges (revolutions per second), overlapping widely:
  - SLOW: 1/240 Hz (4 minutes per revolution) to 25 Hz
  - FAST (the default): 0.1 Hz to 400 Hz
- ACC warps the phase traveled within the current revolution, giving it a
  sinusoidal speed: `du'/du = 1 - acc cos(2 pi u)`, i.e.
  `u' = u - acc sin(2 pi u) / (2 pi)`, `u` being `p` when spinning forward and
  `1 - p` in reverse. `u'` still goes from 0 to 1 over the revolution, so its
  duration is unchanged (the mean of `du'/du` is 1), and `du'/du >= 1 - |acc|`
  is never negative, so the spin never backs up.
  The right-click menu keeps two other curves as options, neither of which
  matches its speed across the seam between one revolution and the next (which
  is why the sine is the default):
  - linear: `du'/du = 1 + acc (2u - 1)`, i.e. `u' = u + acc u (u - 1)`, a
    steady acceleration, same mean and same ends, monotonic too
  - power: `u' = u ^ (4 ^ acc)`, the phase itself curved, which crowds the
    revolution toward one end
- In STEP mode the warped phase is then snapped down to the DIV divisions of
  a revolution, `floor(p' * N) / N`: the divisions are even round the
  revolution whatever ACC is, which only moves when the steps happen.
- Offset sent to every slot: `360 * p'` degrees (`p'` being the warped phase),
  wrapped to [-180, 180).
- OUT: `10 * p'` V.

### Clock modes

- SYNC off: the phase advances at `rate * sampleTime`, the rate FREQ sets.
- SYNC on: FREQ picks a ratio of the clock from /8, /6, /4, /3, /2, x2/3, x1,
  x3/2, x2, x3, x4, x6, x8 (negative on the left half of the knob, stopped at
  the center). The ratios are of a *beat*, which is one pulse of the internal
  clock and `beatPulses` of an external one (the menu setting above): the
  phase advances continuously at `ratio / beatPeriod` and is realigned at the
  start of each pattern, every `clocks * beatPulses` pulses, `clocks` being
  the denominator of the ratio (8 for /8, 3 for x2/3, 2 for x3/2, 1 for the
  whole multiplications), so it never drifts.
- The realignment never moves the spin (`SP4TSpin::alignPhase()`): it sets a
  rate that lands the end of the revolution on the start of a pattern, the
  signed error to that start -- the short way round, so never more than half a
  revolution -- spread over `span` patterns as a rate added to the phase step.
  Notes on it:
  - `span` is the fewest patterns that keep the correction within
    `RESYNC_DEVIATION` of the nominal rate,
    `ceil(|error| / (deviation * patternRevolutions))`. The bounds 0.5 and
    0.125 therefore take one and four patterns at worst, which is what the
    menu names them, while a small error takes a single pattern either way.
  - it is worked out afresh at every pattern and never scheduled ahead, so the
    period behind it can change underneath -- a tempo that moves, or a guessed
    period replaced by a measured one -- with nothing left over for the next
    pattern to undo. The re-planning is self-consistent: what is left of the
    error asks for one pattern fewer, so the rate holds until the boundary it
    was aimed at and the landing is exact.
  - `correctionSamples` bounds a correction to its own pattern, so one cannot
    outlive a clock that has stopped ticking.
  - the window is the pattern, so it already scales with the ratio: four
    beats at /4, one at x1 and above.
  - the deviation is a share of the nominal rate, so the spin never backs up
    to catch up, and a revolution is always travelled whole -- which is what a
    map slot on a divided frequency counts to know which of its own
    revolutions it is in.
  - the correction travels through the phase wrap, so that revolution count
    takes care of itself. Only the instant resync mode jumps, and that one has
    to finish the revolution it lands in by hand.
- STEP on: the phase it sends out is snapped to the DIV divisions of a
  revolution (see above), whether SYNC is on or not.
- While SYNC is on the phase is taken back to 0 whenever what it follows
  changes, rather than carrying on out of step: as SYNC is switched on, as the
  clock cable is patched or unpatched, as FREQ picks another ratio, and as
  the pulses per beat change, so that a synced spin sets off from the knobs
  and in step with its clock.
- The clock is the one patched into CLK, or an internal clock of
  `internalBpm` beats per minute while nothing is. An external clock is
  measured between its triggers: its first trigger restarts the spin from the
  knobs and keeps a pulse's share of the internal period as a first guess
  (`internalPeriod / beatPulses`, which is the real thing when the pulses per
  beat are set right), the second measures it. The internal clock runs whether or not it is being followed,
  so that it is in step with itself when a cable goes.
- RESET is a trigger in every mode, also while the spin is stopped, and
  restarts the internal clock with the phase. The RESET button of the panel
  does the same, read in `process()` with a `dsp::BooleanTrigger` rather than
  in the widget: what it does belongs to the spin, not to the UI.

### Rest of a new module

- `plugin.json`: slug `SP4T-Spin`, name "SP4T Spin", description "Ambisonic
  Angle Spinner", tags e.g. "LFO", "Utility", `manualUrl`
  `https://sp4t.nun4tak.net/modules/spin.html`
- `doc/modules/spin.md`, its card and toctree entry in `doc/modules/index.md`
  (utilities); the page explains the two switches and the conflict with other
  mappers.
- The host interface is added to Rotate, Stereo In, Source4 In, Focus and
  Probe without changing their parameter order.
