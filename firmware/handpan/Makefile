CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size
S       = ../shared/
OUT     = ../../build/fw
CFLAGS  = -mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16 -O2 -ffp-contract=fast -std=c11 -Wall -Wextra -Werror \
          -Wdouble-promotion -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -I. -I$(S)
LDFLAGS = -nostdlib -T $(S)link.ld -Wl,--gc-sections
# ADR 0009: the main loop (the image itself and COLD) for size, the audio interrupt (HOT) for speed: 64 KB of flash (ADR 0011).
# ADR 0010: COLD with link-time optimization.
COLD    = $(S)board.c $(S)leds.c $(S)capsense.c $(S)power.c settings.c $(S)imu.c $(S)touch.c $(S)bump.c controls.c $(S)dial.c $(S)daily.c handdrum.c \
          usb.c
HOT     = $(S)audio.c mix.c $(S)modal.c drums.c bass.c handpan.c ambience.c room.c rainstick.c uac.c
COMMON  = $(COLD) $(HOT)
IMAGES  = m4 m5 probe_power probe_settings probe_pads probe_motion probe_usb play
DAILY   = orba orba_fault orba_hang

all: $(IMAGES:%=$(OUT)/%.bin) $(DAILY:%=$(OUT)/%.bin)

define link
	mkdir -p $(OUT)
	$(CC) $(CFLAGS) -Os -flto $(DEFS) -nostdlib -r $< $(COLD) -o $(OUT)/$*.cold.o
	$(CC) $(CFLAGS) $(DEFS) $(LDFLAGS) -Wl,-Map=$(OUT)/$*.map $(OUT)/$*.cold.o $(HOT) -o $(OUT)/$*.elf -lgcc
	$(OBJCOPY) -O binary $(OUT)/$*.elf $@
	$(SIZE) $(OUT)/$*.elf
endef

$(OUT)/%.bin: %.c $(COMMON) $(wildcard *.h $(S)*.h) $(S)link.ld Makefile
	$(link)

# PRD 0004: the daily image and its crash tests are play.c with DAILY.
$(OUT)/orba.bin: DEFS = -DDAILY
$(OUT)/orba_fault.bin: DEFS = -DDAILY -DCRASH_TEST=1
$(OUT)/orba_hang.bin: DEFS = -DDAILY -DCRASH_TEST=2
$(DAILY:%=$(OUT)/%.bin): $(OUT)/%.bin: play.c $(COMMON) $(wildcard *.h $(S)*.h) $(S)link.ld Makefile
	$(link)

clean:
	rm -rf $(OUT)

.PHONY: all clean
