CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size
S       = ../shared/
OUT     = ../../build/fw2
CFLAGS  = -mcpu=cortex-m7 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16 -O2 -ffp-contract=fast -std=c11 -Wall -Wextra -Werror \
          -Wdouble-promotion -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -I. -I$(S)
LDFLAGS = -nostdlib -T $(S)link.ld -Wl,--gc-sections
# Looper PRD 0001: the looper, a second firmware. The modules in ../shared/ are shared with ../handpan/.
# As ../handpan/ (ADR 0009, ADR 0010): the main loop (COLD) for size with link-time optimization, the audio interrupt
# (HOT) for speed.
COLD    = $(S)board.c $(S)leds.c $(S)capsense.c $(S)power.c $(S)imu.c $(S)touch.c $(S)dial.c $(S)daily.c chromatic.c keys.c looper.c grooves.c menu.c \
          store.c $(S)bump.c
HOT     = $(S)audio.c mix.c $(S)modal.c chip.c voices.c

all: $(OUT)/loop.bin $(OUT)/looper.bin $(OUT)/probe_store.bin

define link
	mkdir -p $(OUT)
	$(CC) $(CFLAGS) -Os -flto $(DEFS) -nostdlib -r $< $(COLD) -o $(OUT)/$*.cold.o
	$(CC) $(CFLAGS) $(DEFS) $(LDFLAGS) -Wl,-Map=$(OUT)/$*.map $(OUT)/$*.cold.o $(HOT) -o $(OUT)/$*.elf -lgcc
	$(OBJCOPY) -O binary $(OUT)/$*.elf $@
	$(SIZE) $(OUT)/$*.elf
endef

# loop (image 60) is the test image, looper (61) the daily image: loop.c with DAILY.
$(OUT)/looper.bin: DEFS = -DDAILY
$(OUT)/loop.bin $(OUT)/looper.bin: $(OUT)/%.bin: loop.c $(COLD) $(HOT) $(wildcard *.h $(S)*.h) $(S)link.ld Makefile
	$(link)

# M0: the flash test of sector 5, with only what it needs.
$(OUT)/probe_store.bin: probe_store.c $(S)board.c $(S)leds.c store.c $(wildcard *.h $(S)*.h) $(S)link.ld Makefile
	mkdir -p $(OUT)
	$(CC) $(CFLAGS) -Os -flto $(LDFLAGS) -Wl,-Map=$(OUT)/probe_store.map $< $(S)board.c $(S)leds.c store.c -o $(OUT)/probe_store.elf -lgcc
	$(OBJCOPY) -O binary $(OUT)/probe_store.elf $@
	$(SIZE) $(OUT)/probe_store.elf

clean:
	rm -rf $(OUT)

.PHONY: all clean
