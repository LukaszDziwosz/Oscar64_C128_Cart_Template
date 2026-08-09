OSCAR64_DIR := tools/oscar64
OSCAR64_BUILD_DIR := build/oscar64/build
OSCAR64_INSTALL_DIR := build/oscar64/install
OSCAR64 := $(OSCAR64_INSTALL_DIR)/bin/oscar64
BUILD_DIR := build
CRT := $(BUILD_DIR)/hello-c128-32k.crt
BIN := $(BUILD_DIR)/hello-c128-32k.bin

.PHONY: all oscar64 cartridge eprom clean

all: cartridge eprom

# Oscar64 is deliberately sourced from its Git main branch via the submodule.
oscar64:
	@git -C $(OSCAR64_DIR) apply --reverse --check ../../patches/oscar64-c128-crt-autostart.patch >/dev/null 2>&1 || git -C $(OSCAR64_DIR) apply --whitespace=nowarn ../../patches/oscar64-c128-crt-autostart.patch
	cmake -S $(OSCAR64_DIR) -B $(OSCAR64_BUILD_DIR) -G Ninja -DCMAKE_BUILD_TYPE=Release
	cmake --build $(OSCAR64_BUILD_DIR) --parallel
	cmake --install $(OSCAR64_BUILD_DIR) --prefix $(OSCAR64_INSTALL_DIR)

cartridge: $(CRT)

eprom: $(BIN)

$(CRT): hello.c patches/oscar64-c128-crt-autostart.patch | oscar64
	mkdir -p $(BUILD_DIR)
	$(OSCAR64) -tm=c128 -tf=crt32 -cname="C128 Hello World" -o=$@ $<

# A C128 CRT32 contains a 64-byte CRT header and two 16-byte CHIP headers.
# Concatenate the two 16 KB CHIP payloads in CPU-address order for a 27C256.
$(BIN): $(CRT)
	dd if=$< of=$@ bs=1 skip=80 count=16384 status=none
	dd if=$< of=$@ bs=1 skip=16480 count=16384 seek=16384 conv=notrunc status=none

clean:
	rm -rf $(BUILD_DIR)
