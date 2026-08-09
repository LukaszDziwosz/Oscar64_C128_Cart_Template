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

`hello.c` places Oscar64's `startup` section at `$8000` in the cartridge ROM.
This is essential: the C128 cartridge reset vectors execute from ROM, while the
default startup placement is RAM. The sample also initializes the standard
80-column VDC text display directly, because a cartridge starts before the
normal C128 screen setup.

To update Oscar64 later, move the submodule to the newest upstream `main` commit and record the new submodule revision:

```sh
git -C tools/oscar64 checkout main
git -C tools/oscar64 pull --ff-only origin main
git add tools/oscar64
```

## Temporary Oscar64 compatibility patch

`patches/oscar64-c128-crt-autostart.patch` is applied automatically before Oscar64 is built. It changes the C128 CRT startup ID from `$ff` (BASIC cold start) to `$01` (direct cartridge cold start) and establishes the required C128 cartridge/KERNAL environment before Oscar64's generic runtime runs. Remove it once the equivalent change lands upstream.
