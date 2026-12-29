# MarkovBox

## Author

Oktawian Bieszke, Marcin Ptasiński, Mikołaj Domiński, Oliver Tyszko

## Description

MarkovBox - The self-composing synthesizer.

## Cloning

If you already cloned without submodules:

```sh
git submodule update --init --recursive
```

## Building

Requires the [ARM GCC toolchain](https://gitlab.arm.com/tooling/gnu-toolchains-for-arm).

From `src/firmware` run:

```sh
make clean
make all
```
## PC build

The DSP engine can be built and tested on a PC without a Daisy Seed:

```sh
make pc
./build_pc/MarkovBox   # writes output.wav
```

## FM emulator

`fm_emulator` lets you change operator parameters interactively or from a
script, render the result to WAV, and optionally play it:

```sh
make pc-emulator
./build_pc/fm_emulator
./build_pc/fm_emulator --preset presets/bell.txt   # load preset, then stay interactive
./build_pc/fm_emulator --script presets/bell.txt   # run preset, then exit
```

`--out` and `--seconds` set the defaults for a bare `render` command; explicit
`render <seconds> <file>` arguments override them. A preset is executed like a
script, but after loading it the emulator enters interactive mode.

Interactive commands:

```text
note <hz>
off
ratio <op> <value>
fixed <op> <hz>
usefixed <op> <0|1>
level <op> <value>
volume <value>
show
preset <file>
render [seconds] [file]
play [file]
help
quit
```

Operator indices are `0..3`. The temporary chain is `op3 -> op2 -> op1 -> op0 (carrier)`.

## Flashing

Flashing over USB DFU (you must press `BOOT` + `RESET` buttons before flash):

```sh
make program-dfu
```

Or with an ST-Link connected:

```sh
make program
```
