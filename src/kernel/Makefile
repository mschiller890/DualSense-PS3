# Builds ds5k.bin, ds5p.bin, ds4k.bin and ds4p.bin (raw, position independent LV2 kernel payloads)
# and nex.bin (PS2 emulator hooks, linked at 0x2D0000) with PSL1GHT.
PREFIX ?= $(PS3DEV)/ppu/bin/ppu-
CC := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
OBJDUMP := $(PREFIX)objdump
LV2_ELF ?= /tmp/opencode/lv2_493.elf
VERIFY_PAYLOAD := ../../tools/verify_kernel_payload.py
# Zero keeps the released behavior. A candidate may opt in one ESP32 BD_ADDR.
BRIDGE_BDADDR ?= 0ULL
CFLAGS := -O2 -fno-unroll-loops -fno-peel-loops -fno-tree-vectorize -fno-align-functions -fno-align-loops -fno-align-jumps -fno-align-labels -mcpu=cell -m64 -ffreestanding -fno-builtin -nostdlib -fno-jump-tables -fno-tree-loop-distribute-patterns \
          -fno-asynchronous-unwind-tables -fno-stack-protector -mtraceback=no -Wall -Wextra -Werror

all: ds5k.bin ds5p.bin ds4k.bin ds4p.bin nex.bin check

ds5k.elf: start.S ds5k.c ds5k.h kcommon.h payload.ld
	$(CC) $(CFLAGS) -Os -T payload.ld -Wl,--no-dynamic-linker -o $@ start.S ds5k.c

ds5p.elf: pstart.S ds5p.c ds5k.h kcommon.h payload.ld
	$(CC) $(CFLAGS) -T payload.ld -Wl,--no-dynamic-linker -o $@ pstart.S ds5p.c

ds4k.elf: ds4start.S ds4k.c ds5k.h kcommon.h payload.ld
	$(CC) $(CFLAGS) -T payload.ld -Wl,--no-dynamic-linker -o $@ ds4start.S ds4k.c

ds4p.elf: ds4pstart.S ds4p.c ds5k.h kcommon.h payload.ld
	$(CC) $(CFLAGS) -T payload.ld -Wl,--no-dynamic-linker -o $@ ds4pstart.S ds4p.c

nex.elf: nexstart.S nex.c nex.ld
	$(CC) $(CFLAGS) -T nex.ld -Wl,--no-dynamic-linker -o $@ nexstart.S nex.c

# linked into the PS2 emulator by ps2_netemu/netemu_patch.py (raw code at 0x2D0000)
nex.bin: nex.elf
	$(OBJCOPY) -O binary -j .text $< $@

ds5k.bin: ds5k.elf mkpad.py $(VERIFY_PAYLOAD)
	python3 $(VERIFY_PAYLOAD) $<
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS5K_CTX_OFF
	python3 $(VERIFY_PAYLOAD) $< --code $@.code --image $@

ds4k.bin: ds4k.elf mkpad.py $(VERIFY_PAYLOAD)
	python3 $(VERIFY_PAYLOAD) $< --limit DS4K_CTX_OFF
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS4K_CTX_OFF
	python3 $(VERIFY_PAYLOAD) $< --limit DS4K_CTX_OFF --code $@.code --image $@

ds4p.bin: ds4p.elf mkpad.py ds4_bt_record.bin $(VERIFY_PAYLOAD)
	python3 $(VERIFY_PAYLOAD) $< --limit DS4P_TPL_OFF
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS4P_TPL_OFF DS4P_TPL_OFF ds4_bt_record.bin
	python3 $(VERIFY_PAYLOAD) $< --limit DS4P_TPL_OFF --code $@.code --image $@

ds5p.bin: ds5p.elf mkpad.py ds5_bt_record.bin $(VERIFY_PAYLOAD)
	python3 $(VERIFY_PAYLOAD) $< --limit DS5P_TPL_OFF
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS5P_TPL_OFF DS5P_TPL_OFF ds5_bt_record.bin
	python3 $(VERIFY_PAYLOAD) $< --limit DS5P_TPL_OFF --code $@.code --image $@

# Separate candidate outputs: changing the allowlist never reuses a stale build
# or overwrites the released payload. Use size optimization for this opt-in
# bridge variant to keep rumble support below DS5K_CTX_OFF.
# Example BRIDGE_BDADDR=0xC0CDD68D8F4EULL.
bridge: ds5k-bridge.bin check-bridge

ds5k-bridge.elf: start.S ds5k.c ds5k.h kcommon.h payload.ld FORCE
	@test "$(BRIDGE_BDADDR)" != "0ULL" || { echo "Set BRIDGE_BDADDR to the bridge address"; exit 1; }
	$(CC) $(CFLAGS) -Os -DDS5K_BRIDGE_BDADDR=$(BRIDGE_BDADDR) -T payload.ld -Wl,--no-dynamic-linker -o $@ start.S ds5k.c

ds5k-bridge.bin: ds5k-bridge.elf mkpad.py $(VERIFY_PAYLOAD)
	python3 $(VERIFY_PAYLOAD) $<
	$(OBJCOPY) -O binary -j .text $< $@.code
	python3 mkpad.py $@.code $@ DS5K_CTX_OFF
	python3 $(VERIFY_PAYLOAD) $< --code $@.code --image $@

.PHONY: FORCE bridge check-bridge check firmware-check clean
FORCE:

# Refuse a payload that touches its own TOC/.rodata/.data (r2 is the kernel TOC at runtime).
check: ds5k.elf ds5p.elf ds4k.elf ds4p.elf nex.elf
check-bridge: ds5k-bridge.elf
check check-bridge:
	@for e in $^; do \
	  case $$e in \
	    ds5k.elf|ds5k-bridge.elf) python3 $(VERIFY_PAYLOAD) $$e --limit DS5K_CTX_OFF || exit 1;; \
	    ds5p.elf) python3 $(VERIFY_PAYLOAD) $$e --limit DS5P_TPL_OFF || exit 1;; \
	    ds4k.elf) python3 $(VERIFY_PAYLOAD) $$e --limit DS4K_CTX_OFF || exit 1;; \
	    ds4p.elf) python3 $(VERIFY_PAYLOAD) $$e --limit DS4P_TPL_OFF || exit 1;; \
	  esac; \
	  $(OBJDUMP) -h $$e | awk '$$2 ~ /^\.(rodata|toc|got|data|bss)$$/ && $$3 !~ /^0+$$/ {print "non-empty section " $$2; bad=1} END {exit bad}' || exit 1; \
	  ! $(OBJDUMP) -d $$e | grep -E '\(r2\)' | grep -v '80 02 00 0[0-9]' || { echo "$$e uses r2 (TOC)"; exit 1; }; done
	@echo "payload check OK"

# Explicit firmware-dependent check; the decrypted ELF is not distributed.
firmware-check:
	python3 ../../tools/verify_kernel_firmware.py "$(LV2_ELF)"

clean:
	rm -f nex.elf nex.bin ds4k.elf ds4k.bin ds4k.bin.code ds4p.elf ds4p.bin ds4p.bin.code \
	      ds5k.elf ds5k.bin ds5k.bin.code ds5p.elf ds5p.bin ds5p.bin.code \
	      ds5k-bridge.elf ds5k-bridge.bin ds5k-bridge.bin.code
