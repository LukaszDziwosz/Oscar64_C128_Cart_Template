# C128 32 KB cartridge Hello World

This project builds a generic 32 KB C128 cartridge image from `hello.c`.

It is built with the `c128cart` branch of the shared Oscar64 clone, checked out
as a git worktree at `~/Developer/oscar64-c128cart` (override with
`make OSCAR64_CART_HOME=...` or `make OSCAR64=...`). That branch is upstream
`main` plus one commit with the C128 cartridge cold-start fix described below.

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

To update Oscar64 later, refresh upstream once in the shared clone, then rebase
the cartridge branch and rebuild the compiler:

```sh
git -C ~/Developer/oscar64 fetch origin
git -C ~/Developer/oscar64-c128cart rebase origin/main
make -C ~/Developer/oscar64-c128cart/make compiler
```

## C128 cartridge cold-start fix

The `c128cart` branch changes Oscar64's `include/crt.c` for C128 CRT targets.
Upstream already uses the `$01` (direct cartridge cold start) ID unless
`OSCAR_C128_CRT_BASIC` is defined. The branch additionally resets the stack,
establishes the C128 cartridge/KERNAL environment and preserves the
reset-selected internal/external ROM mapping before Oscar64's generic runtime
runs. Drop the branch once the equivalent change lands upstream.
