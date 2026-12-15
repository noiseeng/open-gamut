# Agent rules for open-gamut

## Commands

- `npm run setup` once; `npm run build` after every change. The build uses `-Wall -Wextra -Werror`, so a
  warning is a failure.
- `npm run flash [-- <name>]` writes `build/ship/<name>/<name>.bin` over USB DFU. It does not build.
- `npm run debug [-- <name>] [test|debug|ship] [--probe usb|jlink|stlink]` builds (default `test`), loads it
  and prints its log; `bug_print` output appears there. `HUMANS.md` covers the options.
- `flash`, and `debug` over USB, restart a running firmware into the STM32 ROM bootloader by themselves. If
  `npm run flash -- --list` shows no device, ask the user to enter the bootloader by hand (steps in
  `HUMANS.md`).
- `.claude/skills/gamut-flash` and `.claude/skills/gamut-debug` cover these commands and their failure modes;
  read the matching one before building, flashing or debugging.
- `.claude/skills/gamut-crash` covers a crash, lockup or reboot loop. Read it before touching a module that has
  stopped.
- `.claude/skills/gamut-new-firmware` covers starting a firmware from `chords`. Read it before writing one.

## Writing a firmware

- Two firmwares: `chords` is `src/gamut_open_chords.h`, instantiated as `brd_gamut<app, gamut_usb>` by
  `src/open_gamut_chords_main.cpp`; `ringing` is `src/gamut_open_ringing.h` and `src/open_gamut_ringing_main.cpp`.
  `flash` and `debug` need the name. Everything under `src/lacerti/` and the other `src/` directories is board support: do not edit it.
- The target is a Cortex-M0 at 48 MHz: no FPU, no hardware divide, 64 KB flash, 16 KB RAM. Use integer or
  fixed-point arithmetic. No heap, no `throw`, no RTTI. 16 KB of flash is the settings area.

## The app contract

`brd_gamut<app_t, usb_t>` (`src/lacerti/prd/gamut/brd_gamut.h`) uses these members of the app:

- `save_t` and a public `save_t save`: the settings. `save_t` has `is_valid()` and `defaults()`, and its size
  is a multiple of 4. The board loads it before `init` and writes it to flash 2 s after it last changed. The
  app never calls flash.
- `init(const gamut_inp&, gamut_out&)` once, after the boot LED sweep.
- `step(const gamut_inp&, gamut_out&)` every main-loop pass. It must return quickly and never wait.

`gamut_inp`: `center`, `spread`, `direction`, `length`, `form_cv`, `flavor_cv` are unquantized `uint16_t`;
`toggle[3]` (Flavor, Count, Maj/Min/Sym) are positions 0–2, left to right; `gates[4]`/`trigs[4]` are levels and edges (+1 rising, −1 falling);
`mom_gate`/`mom_trig` the button (+1 on press); `reset_gate`/`reset_trig` the reset input; `hold` is true once
when the button has been held 2 s; `clk` is a free-running timer at `CLK_HZ`.

`gamut_out`: `pitch[4]` are DAC codes, 1024 per semitone (`chromatic_to_dac(note)`, notes 0–63); `gate[4]`; `led[6]`
(`numerus::color`; LED 6 has no green). It persists between steps.

Holding the button at power-on runs the board's hardware test instead of the app.

## The chords firmware

Four-note chords stacked from a scale (`gamut_open_chord`), lowest note on lane 1. Every knob is a list of
detents and every detent changes the chord:

| Control | Panel | Picks |
|---|---|---|
| `center` | Root | scale degree I–VII, then I an octave up |
| `length` | Length | which stack tones: 1-3-5-8, 1-3-5-7, 1-3-7-9, 1-5-7-9, 1-7-9-11, 1-9-11-13 |
| `spread` | Spread | voicing: close, drop-2, drop-3, drop-2-and-4, open |
| `direction` | Down/Up | inversion: each detent moves the lowest note above the highest, 8 detents up |
| `toggle[0]` | Flavor | the third as is, suspended to the fourth, suspended to the second |
| `toggle[1]` | Count | stack in thirds, fourths or seconds |
| `toggle[2]` | Maj/Min/Sym | major, natural minor or whole-tone scale |
| `flavor_cv` | Scale jack | adds scale degrees to Root, one octave of degrees per fifth of its range |
| `form_cv` | M/M/S jack | transposes in semitones (`INPUT_SEMITONES` across its range) |

A rising edge on a gate input latches that lane's note from the current chord; its gate output follows the
input. Notes above 63 drop by octaves. LEDs 1–4 show the notes.

## The ringing firmware

Change ringing on 3–12 bells. `gamut_open_method` holds the methods as the places that stay put in each change,
`gamut_open_ringer` rings one touch, and `gamut_open_ringing` maps four ringers to the panel. `HUMANS.md` lists
the controls.

- Bell 0 is the treble (highest note). Rounds is the bells in order.
- Below `MIN_METHOD_BELLS` (Plain Bob 4, Stedman and Grandsire 5) a method is Plain Hunt. Below `MIN_CALL_BELLS`
  (5) there are no calls.
- Stedman and Grandsire ring on an odd number of bells. `working` is that number; with an even bell count the tenor
  covers. A change to one of them while the tenor is not last returns to rounds.
- `is_call_change` marks where a call is decided: before the end of a lead, or twice in a Stedman lead. Stedman
  on 5 working bells has singles in the middle of a six and no bobs.
- A ringer rings rounds until `request_start`; start and stop take effect at the next row (the next handstroke in
  tower style). It stops by itself when its row is back in rounds.
- `bells` and `method_bells` are latched while any ringer runs; Spread then changes only `played`, which adds
  negative (higher) bells before the row or cuts the end of it.
- A method change takes effect at the next lead; a Maj/Min/Sym switch change restarts from rounds. A Count change
  rebuilds lanes 2–4 from `history`, the last `HISTORY` rows of lane 1. Reset sets `place` to 0, replaying the row.
- Calls are a hash of a count of call positions, 30% bobs and 5% singles, so they are the same in every lane.
  `long_touch` turns them on. `plain` is the row without calls; `to_plain` jumps to it.
- Canon lanes are `CANON_ROWS` rows apart. Length and Down/Up gate each lane to a window of `gate_count` bells
  starting at `gate_starts[lane]`; bells outside it rest.
