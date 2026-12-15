Detailed Usage
===

## Setup

```sh
npm i
npm run setup
```

`npm i` installs the build scripts' npm dependencies.
`npm run setup` downloads gcc 13.3.1 and OpenOCD for your OS into `tools/`.

## Build

```sh
npm run build
npm run build -- --config test
npm run build -- --config debug chords
```

With no name every firmware in `build.json` is built. There are three configs:

* `ship` (default): optimized for speed, no asserts, no logging.
* `test`: optimized for speed, with asserts and log printing.
* `debug`: optimized for size, with asserts, log printing and the `DEBUG` defines.

The image is `build/<config>/<name>/<name>.bin`, with the `.elf` and `.map` next to it. The whole image,
including the 16 KB settings area, must fit in 64 KB of flash; the link fails when it does not.

## Flash over USB

```sh
npm run flash -- chords
npm run flash -- ringing
npm run flash -- --list
```

`flash` writes the `ship` image of the firmware you name over USB DFU and verifies it. `--list` shows which DFU devices are visible.

When a firmware built here is running, connect USB and run `flash` or `debug`: the script restarts the module
into the STM32 ROM bootloader (`0483:df11`), writes the firmware and starts it. The module stops playing
while it is written. The first time, or when the firmware has stopped or has no USB, enter the bootloader by
hand:

1. Power off your case and unplug the module.
2. Hold down the small white button on the back of the module.
3. While holding it, connect the module to your computer via USB, then release the button.
4. Run `npm run flash -- <name>`.
5. Unplug USB and put the module back in your case, then connect USB again for the next flash.

A debug probe loads firmware without the bootloader.

On Windows the bootloader needs the WinUSB driver the first time. With the module in its bootloader, run
[Zadig](https://github.com/pbatard/libwdi/releases/download/v1.5.1/zadig-2.9.exe), choose "List All Devices" in
the Options menu, select "STM32 BOOTLOADER" in the dropdown, select "WinUSB" to the right of the arrow, then
click "Install Driver/Replace Driver".

The name can be left out only when `build.json` lists one firmware.

Flashing resets the saved settings.

The image limit is 65,536 bytes. A `test` build is larger than `ship`: a firmware that fits as `ship` may not fit as
`test`.

### Is it running?

* The LEDs sweep through colors for about 4 seconds at every power-up, before your app runs.
* With USB connected, `npm run flash -- --list` shows `0483:4e47 runtime DFU (running firmware)`. The bootloader
  shows as `0483:df11 DFU bootloader`.

If nothing happens after a flash, disconnect USB and power, power the module again without holding a button and
run `--list`:

* No device and no LED sweep: the firmware isn't starting. Enter the bootloader by hand and flash again.
* LED sweep but no device, or "Device Descriptor Request Failed" in Windows: the firmware started but its USB
  isn't answering. Enter the bootloader by hand and flash again.

To go back to the original firmware, use the same bootloader steps with the
[Noise Engineering firmware page](https://noiseengineering.us/portal/firmware/).

## Debug and print

```sh
npm run debug -- ringing
npm run debug -- chords test --probe stlink
npm run debug -- chords debug --no-build
```

`debug` builds the `test` config (or the one you name), loads it and streams the log, which is where
`bug_print` output goes. Ctrl-c stops it.

* `--probe usb` (the default) needs only the USB cable once a firmware built here is running (see above).
* `--probe jlink` uses a SEGGER J-Link. Install its software from SEGGER to its default location;
  `npm run find-jlink` shows which install will be used.
* `--probe stlink` uses an ST-Link through the OpenOCD `setup` downloaded.
* `--no-build` loads what is already built.
* `--no-rtt` loads and exits. `ship` builds have no log, so this is implied.

A crash or failed assert stops the core, so the USB log goes silent and prints no report. Put the module in
its ROM bootloader to flash it again, or attach a probe to see where it stopped.

Disconnect the USB cable while reading the log with a probe: the firmware can't tell that a probe is attached,
so with both connected part of the log goes to USB and never reaches the probe.

## Test mode

Hold the button down while the module powers up to enter a hardware test mode: your app does not run, and the
LEDs show the controls. Power cycle to leave it. If your firmware seems to do nothing, check you weren't holding
the button.

## The chords firmware

`chords` plays four-note chords built from a scale. Every knob clicks through a short list, and each step
changes the chord.

| Control | What it does |
|---|---|
| Root | the scale degree the chord is built on, I to VII, then I an octave up |
| Length | which notes are stacked: triad and octave, seventh, then ninths, elevenths and thirteenths |
| Spread | voicing, from close to wide |
| Down/Up | inversions: each step moves the lowest note to the top |
| Flavor | the third as is, suspended to the fourth, or to the second, left to right |
| Count | stack in thirds, fourths or seconds, left to right |
| Maj/Min/Sym | major, minor or whole tone, left to right |
| Scale | CV: moves Root through the scale, an octave of degrees per fifth of its range |
| M/M/S | CV: transposes in semitones |
| In 1–4 | a rising edge picks up that lane's note from the current chord |
| CV Out, Trig Out 1–4 | the notes, lowest on lane 1; each Trig Out follows its In |

All knobs and switches left is a major triad with its octave on C.

## The ringing firmware

`ringing` plays English change ringing: every bell sounds once per row, and the order changes from row to row.
Rounds is the bells from highest (the treble) to lowest (the tenor).

A method is a sequence of rows that ends back in rounds; bobs and singles are calls that vary it and make it longer.

| Control | What it does |
|---|---|
| Root | pitch of the tenor |
| Spread | number of bells, 3 to 12. While a method runs the bells in the method stay fixed; more adds bells above the treble at the start of each row, fewer cuts bells from the end of each row |
| Length | how many bells of each row a lane plays, from none to all. In Canon and Row only |
| Down/Up | which bells each lane plays when Length is less than all. Centered all lanes play the same bells; right moves lane 1 toward the treble and lane 4 toward the tenor; left the opposite. In Canon and Row only |
| Maj/Min/Sym | how the bells ring, left to right: every bell in the method; the tenor tolling last in every row; tower style, an even number of bells with a silent beat after every second row. Moving it restarts from rounds |
| Flavor | Stedman, Plain Bob or Grandsire, left to right |
| Count | how the lanes share the ringing: Canon, Split or Row, left to right |
| M/M/S | major, minor or whole tone bells. Major with nothing patched |
| Scale | CV for the method |
| In 1–4 | clocks |
| Button | tap: start the method from rounds, or stop it. Hold 2 s: calls on or off, either when starting or while the method runs |
| Reset | the next clock rings the current row again from its first bell. A reset with each row's first clock holds that row |
| CV Out, Trig Out 1–4 | the bells |
| LEDs 1–4 | the bell each lane last rang, red for the treble |
| Scale LED | method: green Stedman or Plain Hunt, blue Plain Bob, red Grandsire. Dim with calls off, bright with calls on |
| Length LED | magenta in rounds, otherwise red and blue on alternate rows |

* Canon: each lane rings every bell from its own In, two rows behind the lane before it.
* Split: In 1 rings one set of bells, dealt to lanes 1, 2, 3, 4, 1 and so on. In 2–4, Length and Down/Up are not
  used.
* Row: each clock moves a lane to the next row. Lane 1 plays the bell in first place, lane 2 second, and so on.

Changing Count keeps the ringing going: in Canon lanes 2–4 pick up where lane 1 was two, four and six rows ago.

The bells ring rounds until the button starts the method. It starts on the next row, and stops by itself when every
lane is back in rounds. With calls off that is one plain course. Calls are random, mostly bobs and a few singles,
and make the method much longer before it comes round. Turning calls off jumps to the row the method would have
reached without them, so it comes round within the plain course.

In Row with Plain Bob each bell holds first place for two rows, so lane 1 plays its notes in pairs.

Stedman and Grandsire are for odd numbers of bells. With an even number the tenor covers: it rings last in every
row while the others ring the method. Changing to one of them while the tenor is elsewhere returns to rounds.

A lead is twice as many rows as there are bells in the method, or 12 rows in Stedman. Plain Bob and Grandsire
have one call at the end of a lead; Stedman has two. On 5 bells, or 6 with the cover, Stedman has singles but no
bobs. With 3 bells the method is always Plain Hunt; with 4 Stedman and Grandsire play as Plain Hunt and Plain Bob
is the full 24 rows. Neither has calls.

### Things to try

One voice playing every bell: Count left (Canon), Maj/Min/Sym left, Length right, nothing in the M/M/S and Scale
CVs, a clock in In 1, pitch from CV Out 1 and gates from Trig Out 1. Each clock is one bell. Set the bells and
method, then tap the button. The method comes back to rounds and stops after the rows below.

| Method | Flavor | Bells | Spread | Rows | Clocks |
|---|---|---|---|---|---|
| Plain Bob Minimus | middle | 4 | about 15% | 24 | 96 |
| Plain Bob Minor | middle | 6 | about 35% | 60 | 360 |
| Plain Bob Major | middle | 8 | about 55% | 112 | 896 |
| Grandsire Doubles with cover | right | 6 | about 35% | 30 | 180 |
| Grandsire Triples with cover | right | 8 | about 55% | 70 | 560 |
| Stedman Doubles with cover | left | 6 | about 35% | 60 | 360 |
| Stedman Triples with cover | left | 8 | about 55% | 84 | 672 |

Then hold the button for 2 s while it rings to add calls. Turn Length down and Down/Up away from the center with
all four lanes patched for interlocking rhythms.

## Making your own firmware

Edit `src/gamut_open_chords.h`. To keep several firmwares, copy `src/open_gamut_chords_main.cpp` and
`src/gamut_open_chords.h`, rename the app struct, and add
`{ "name": "<name>", "sources": ["src/<your main>.cpp"] }` to `firmwares` in `build.json`.

There is no heap and no FPU: use fixed-size arrays and integer or fixed-point arithmetic. `AGENTS.md` describes
what the board calls on your app and its inputs and outputs.
