---
name: gamut-flash
description: Build a Gamut Repetitor firmware and write it to a module over USB with `npm run build` then `npm run flash`, including putting the module in its DFU bootloader. Use when asked to build, compile, flash, install, update or "put on the module" a ship firmware with no debug probe attached (e.g. "build it", "flash chords", "why won't flash find my module"). To run a test or debug build and read bug_print output, use `gamut-debug`.
---

# gamut-flash

```sh
npm run setup                    # once; downloads gcc and OpenOCD into tools/
npm run build                    # every firmware in build.json, ship config
npm run build -- --config test   # test config: asserts and log on
npm run flash                    # writes build/ship/<name>/<name>.bin over USB DFU
npm run flash -- <name>          # needed when build.json lists more than one firmware
npm run flash -- --list          # show the DFU devices that are visible
```

## Rules

- **`flash` restarts a running firmware into its bootloader by itself.** If `--list` shows no device, a person
  has to put the module in its bootloader (below). Ask the user to do it and wait for them; don't run `flash`
  in a retry loop.
- **Run `npm run build` after every change and before every flash.** `flash` does not build.
- **`flash` only writes the `ship` image.** A `test` or `debug` build goes on with `npm run debug`
  (`gamut-debug`).
- The build uses `-Wall -Wextra -Werror`: a warning is a failure. Fix it rather than adding a `-Wno-` flag.
- The image holds the 16 KB settings area, zero-filled: flashing resets the saved settings. The whole image
  must fit in 64 KB or the link fails.
- Tools come only from `tools/`, never `PATH`. If `tools/` is missing or `tools.json` changed, run
  `npm run setup`.

## Bootloader (DFU) mode

1. Power off the case and unplug the module from it.
2. Hold the small white button on the back of the module.
3. Still holding it, connect the module to the computer over USB, then release it.
4. `npm run flash -- --list` shows the STM32 ROM bootloader, `0483:df11`.

When flashing is done, unplug USB and put the module back in the case.

## Failure modes

- `the "usb" module is not installed` — run `npm install` in the repo root.
- `<bin> not found; run "npm run build -- ..." first` — build the config first.
- `name a firmware; build.json lists a, b` — pass the firmware name.
- `no DFU device with internal flash at 0x8000000 found` — no firmware with USB is running and the module is
  not in its bootloader. Follow the steps above.
- `no DFU bootloader ... appeared within 15s after detach` — `flash` found a running firmware and asked it to
  restart into the bootloader. Use the button instead.
- `device reported dfuERROR` / `would not return to dfuIDLE` — unplug and enter the bootloader again.
- Windows, `--list` shows nothing: install WinUSB with Zadig
  (https://github.com/pbatard/libwdi/releases/download/v1.5.1/zadig-2.9.exe). Options, List All Devices,
  select "STM32 BOOTLOADER", choose WinUSB, Install Driver.
