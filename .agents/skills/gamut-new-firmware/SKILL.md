---
name: gamut-new-firmware
description: Start a new Gamut Repetitor firmware from the chords firmware by copying the entry and the app, registering it in build.json and filling in what the board calls (save, init, step). Use when asked to make, start, add or write a new firmware, sequencer or quantizer for Gamut Repetitor (e.g. "make a sequencer", "new firmware called walk", "what does the board call on my app"). To build and flash it, use `gamut-flash`; to run it with its log, `gamut-debug`.
---

# gamut-new-firmware

## Create it

1. Copy `src/open_gamut_chords_main.cpp` to `src/open_<name>_main.cpp` and `src/gamut_open_chords.h` to
   `src/gamut_<name>.h`.
2. Rename the app struct to `gamut_<name>` in both, and fix the include and the `brd_t` alias in the `.cpp`.
   Leave the `irq_*` functions: the vector table needs every one.
3. Add `{ "name": "<name>", "sources": ["src/open_<name>_main.cpp"] }` to `firmwares` in `build.json`.
4. `npm run build -- <name>`. Once `build.json` lists more than one firmware, `flash` and `debug` need the
   name.

Change only those two files; everything else under `src/` is board support.

## What the board uses

`AGENTS.md` (The app contract) lists the members and every field of `gamut_inp` and `gamut_out`; read it and
`src/lacerti/prd/gamut/brd_gamut.h` rather than guessing a range.

- `save_t` needs `is_valid()` and `defaults()`, and a size that is a multiple of 4. Put a magic value in it,
  and change it when the layout changes so that old settings are rejected.
- Put only what must survive power-off in `save`: each change is written to flash 2 s after it settles.
- `gamut_out` persists, so set only what changes.
- `step` runs every main-loop pass, not at a fixed rate. Take time from `in.clk` (`CLK_HZ`, 48 MHz) with
  unsigned subtraction; it wraps about every 89 s. Use `gates`/`trigs` for clocks.
- The CV inputs are noisy and unquantized. Use hysteresis when turning one into steps; `hui_step`
  (`src/lacerti/hui/hui_step.h`) does it.

## Target rules

Cortex-M0 at 48 MHz, 64 KB flash of which 16 KB is settings, 16 KB RAM:

- No FPU and no hardware divide: integer or fixed point. Prefer shifts and multiplies to `/` and `%` by a
  variable.
- No heap, `throw` or RTTI. Fixed sizes are `std::array` members. Frames over 4096 bytes fail the build.
- 32-bit accesses must be aligned; an unaligned one faults.
- Never wait in `step`.
