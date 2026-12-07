# Needs the c128cart branch of the shared Oscar64 clone (see README).
OSCAR64_CART_HOME ?= $(HOME)/Developer/oscar64-c128cart
OSCAR64 ?= $(OSCAR64_CART_HOME)/bin/oscar64
BUILD_DIR := build
CRT := $(BUILD_DIR)/hello-c128-32k.crt
BIN := $(BUILD_DIR)/hello-c128-32k.bin

.PHONY: all cartridge eprom clean

all: cartridge eprom

cartridge: $(CRT)

eprom: $(BIN)

$(CRT): hello.c
	mkdir -p $(BUILD_DIR)
	$(OSCAR64) -tm=c128 -tf=crt32 -dOSCAR_C128_CRT_BASIC -cname="C128 Hello World" -o=$@ $<

# A C128 CRT32 contains a 64-byte CRT header and two 16-byte CHIP headers.
# Concatenate the two 16 KB CHIP payloads in CPU-address order for a 27C256.
$(BIN): $(CRT)
	dd if=$< of=$@ bs=1 skip=80 count=16384 status=none
	dd if=$< of=$@ bs=1 skip=16480 count=16384 seek=16384 conv=notrunc status=none

clean:
	rm -rf $(BUILD_DIR)
