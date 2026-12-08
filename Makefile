CROSS := rx-elf-

CC      := $(CROSS)gcc
NM      := $(CROSS)nm
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
READELF := $(CROSS)readelf

ARCHFLAGS := \
	-mcpu=rx600 \
	-mlittle-endian-data

CFLAGS := \
	$(ARCHFLAGS) \
	-ffreestanding \
	-Wall \
	-Wextra \
	-O0 \
	-g3

LDFLAGS := \
	$(ARCHFLAGS) \
	-nostdlib \
	-Wl,-T,linker.ld \
	-Wl,-Map,build/kernel.map

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/kernel.elf
OBJS      := \
	$(BUILD_DIR)/start.o \
	$(BUILD_DIR)/kernel.o \
	$(BUILD_DIR)/uart.o \
	$(BUILD_DIR)/lcd.o \
	$(BUILD_DIR)/touch.o \
	$(BUILD_DIR)/cmt.o \
	$(BUILD_DIR)/rspi.o \
	$(BUILD_DIR)/usb.o \
	$(BUILD_DIR)/tick_log.o \
	$(BUILD_DIR)/reboot.o

SIM_DIR ?= ../sakura-sim

.PHONY: all clean inspect test test-boot
.DELETE_ON_ERROR:

all: $(BUILD_DIR)/sketch.bin $(BUILD_DIR)/sketch.elf $(BUILD_DIR)/sketch.map

$(BUILD_DIR)/sketch.elf: $(TARGET)
	ln -sf kernel.elf $@

$(BUILD_DIR)/sketch.map: $(TARGET)
	test -s $(BUILD_DIR)/kernel.map
	ln -sf kernel.map $@

# The linker writes the map alongside the ELF. Re-link if only the map was removed.
ifeq ($(wildcard $(BUILD_DIR)/kernel.map),)
.PHONY: relink
$(TARGET): relink
endif

HOST_CC ?= cc
test: $(BUILD_DIR)/tick-log-test
	./$(BUILD_DIR)/tick-log-test

$(BUILD_DIR)/tick-log-test: tests/tick_log_test.c src/tick_log.c | $(BUILD_DIR)
	$(HOST_CC) -std=c11 -Wall -Wextra -Werror $^ -o $@

test-boot: all
	$(MAKE) -C "$(SIM_DIR)"
	python3 "$(SIM_DIR)/tests/verify_boot.py" $(BUILD_DIR)/sketch.bin --elf $(BUILD_DIR)/sketch.elf \
		--expected-hash-file tests/boot-screen.sha256 --output $(BUILD_DIR)/boot.ppm

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/start.o: src/start.S | $(BUILD_DIR)
	$(CC) $(ARCHFLAGS) -c $< -o $@

$(BUILD_DIR)/uart.o $(BUILD_DIR)/cmt.o $(BUILD_DIR)/lcd.o $(BUILD_DIR)/usb.o $(BUILD_DIR)/touch.o: CFLAGS += -fomit-frame-pointer
$(BUILD_DIR)/kernel.o $(BUILD_DIR)/usb.o: src/usb.h
$(BUILD_DIR)/kernel.o $(BUILD_DIR)/reboot.o: src/reboot.h
$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS) linker.ld
	$(CC) $(LDFLAGS) $(OBJS) -o $@

# The GR-SAKURA USB loader starts at the first instruction of the flat image.
$(BUILD_DIR)/sketch.bin: $(TARGET)
	$(OBJCOPY) -O binary --gap-fill 0xFF --remove-section=.reset_vector $< $@

inspect: $(TARGET)
	$(NM) -n $(TARGET)
	$(OBJDUMP) -h $(TARGET)
	$(READELF) -h $(TARGET)

clean:
	rm -rf $(BUILD_DIR)
