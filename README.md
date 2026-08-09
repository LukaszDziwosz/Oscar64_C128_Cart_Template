# C128 32 KB cartridge Hello World

This project builds a generic 32 KB C128 cartridge image from `hello.c`.

The build requires CMake, Ninja, and a C++17 compiler. It installs the locally
built compiler under `build/oscar64/install/`, alongside Oscar64's runtime
includes, before compiling the cartridge.

Oscar64 is included as a Git submodule that tracks its `main` branch, rather than an Oscar64 release archive. Clone this repository with submodules enabled:

```sh
git clone --recurse-submodules <repository-url>
```

If it was cloned without submodules, initialise the compiler source first:

```sh
git submodule update --init --recursive
```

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
it writes to the VIC 40-column screen when `$D7` bit 7 is clear, or initializes
and writes to the VDC 80-column screen when that bit is set.

## Current file-manager slice

The cartridge currently reads device 8's `$` directory through
`c64/kernalio.h` and displays the volume title, file block counts, and up to 16
entries. It is read-only for now; device selection, keyboard navigation, file
launching, and REU-backed caching are the next layers.

To update Oscar64 later, move the submodule to the newest upstream `main` commit and record the new submodule revision:

```sh
git -C tools/oscar64 checkout main
git -C tools/oscar64 pull --ff-only origin main
git add tools/oscar64
```

## Temporary Oscar64 compatibility patch

`patches/oscar64-c128-crt-autostart.patch` is applied automatically before Oscar64 is built. It changes the C128 CRT startup ID from `$ff` (BASIC cold start) to `$01` (direct cartridge cold start), establishes the required C128 cartridge/KERNAL environment, and preserves the reset-selected internal/external ROM mapping before Oscar64's generic runtime runs. Remove it once the equivalent change lands upstream.
