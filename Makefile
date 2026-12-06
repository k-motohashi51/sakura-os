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
OBJS      := $(BUILD_DIR)/start.o $(BUILD_DIR)/kernel.o $(BUILD_DIR)/uart.o $(BUILD_DIR)/lcd.o $(BUILD_DIR)/cmt.o $(BUILD_DIR)/rspi.o $(BUILD_DIR)/usb.o
OBJS += $(BUILD_DIR)/tick_log.o

.PHONY: all clean inspect

all: $(TARGET) $(BUILD_DIR)/sketch.bin

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/start.o: src/start.S | $(BUILD_DIR)
	$(CC) $(ARCHFLAGS) -c $< -o $@

$(BUILD_DIR)/uart.o $(BUILD_DIR)/cmt.o $(BUILD_DIR)/lcd.o $(BUILD_DIR)/usb.o: CFLAGS += -fomit-frame-pointer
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
