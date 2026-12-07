# C128 32 KB cartridge Hello World

This project builds a generic 32 KB C128 cartridge image from `hello.c`.

It is built with the `c128cart` branch of the shared Oscar64 clone, checked out
as a git worktree at `~/Developer/oscar64-c128cart` (override with
`make OSCAR64_CART_HOME=...` or `make OSCAR64=...`). That branch is upstream
`main` plus the C128 cartridge changes described below.

Build the cartridge with:

```sh
make
```

The resulting image is `build/hello-c128-32k.crt`. The build invokes Oscar64 with `-tm=c128 -tf=crt32`, its C128-only generic 32 KB cartridge format.

It also produces `build/hello-c128-32k.bin`: a headerless 32 KB EPROM image
for a 27C256, ordered as the cartridge's `$8000-$BFFF` ROM followed by its
`$C000-$FFFF` ROM. Use `make eprom` to build only this image (and its CRT
prerequisite). The same image can be used as either an external cartridge or
the C128 internal Function ROM; for the latter, test with
`x128 -intfunc 1 -intfrom build/hello-c128-32k.bin`.

`hello.c` places Oscar64's `startup` section at `$8000` in the cartridge ROM.
This is essential: the C128 cartridge reset vectors execute from ROM, while the
default startup placement is RAM. The sample preserves the active display mode:
it writes to the VIC 40-column screen when `$D7` bit 7 is clear, or to the VDC
80-column screen when that bit is set. It then waits for a key and returns.

## Returning to BASIC

Returning from `main()` (or calling `exit()`) goes back to BASIC, as if the
machine had booted without the cartridge: power-on banner, `READY.`, with an
empty program and BASIC fully usable, in 40 and 80 columns.

The Makefile passes `-dOSCAR_C128_CRT_BASIC`, which makes the `c128cart`
branch's `crt.c` do the following:

- The ID byte is `$FF` rather than `$01`, so the KERNAL's PHOENIX routine
  starts the cartridge through JSRFAR at the end of the BASIC cold start. The
  KERNAL, both video chips and the IRQ are already set up, so the program
  runs with interrupts enabled and can call KERNAL routines such as GETIN.
- The startup code keeps the return address into JSRFAR on the stack, and
  saves zero page `$02-$FF` to the cassette buffer at `$0B00`.
- On exit, BASIC's zero page (`$02-$8F`, which also holds Oscar64's runtime
  registers) and the program's `zeropage` section are put back. Then JMPFAR
  runs the BASIC banner routine (`$419B`) in bank 15, and its RTS returns
  through JSRFAR to PHOENIX and on to `READY.`
- For images of 16 KB or less, the mirror slot at `$C000` is removed from the
  KERNAL's ROM table, so PHOENIX does not start the program a second time.

Without the define, the cartridge uses ID `$01` and takes over the machine
straight from reset. That has no way back to BASIC.

To update Oscar64 later, refresh upstream once in the shared clone, then rebase
the cartridge branch and rebuild the compiler:

```sh
git -C ~/Developer/oscar64 fetch origin
git -C ~/Developer/oscar64-c128cart rebase origin/main
make -C ~/Developer/oscar64-c128cart/make compiler
```

## C128 cartridge changes in the `c128cart` branch

The `c128cart` branch changes Oscar64's `include/crt.c` for C128 CRT targets.
Upstream already uses the `$01` (direct cartridge cold start) ID unless
`OSCAR_C128_CRT_BASIC` is defined. The branch:

- in the `$01` path, resets the stack, establishes the C128 cartridge/KERNAL
  environment and preserves the reset-selected internal/external ROM mapping
  before Oscar64's generic runtime runs;
- in the `OSCAR_C128_CRT_BASIC` (`$FF`) path, adds the clean return to BASIC
  described above.

Drop the branch once the equivalent change lands upstream.
