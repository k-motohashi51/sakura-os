CROSS := rx-elf-

CC      := $(CROSS)gcc
NM      := $(CROSS)nm
OBJDUMP := $(CROSS)objdump

CFLAGS := \
	-mcpu=rx600 \
	-mlittle-endian-data \
	-ffreestanding \
	-Wall \
	-Wextra \
	-O0 \
	-g3

BUILD_DIR := build

.PHONY: all clean inspect

all: $(BUILD_DIR)/kernel.o

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/kernel.o: src/kernel.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

inspect: $(BUILD_DIR)/kernel.o
	$(NM) $<
	$(OBJDUMP) -h $<

clean:
	rm -rf $(BUILD_DIR)
