# Toolchain paths
TOOLS_DIR = tools
CC        = $(TOOLS_DIR)/cmoc
AS        = $(TOOLS_DIR)/lwasm
LD        = $(TOOLS_DIR)/lwlink

# Project files
SRC_DIR   = src
BUILD_DIR = build
TARGET    = $(BUILD_DIR)/dragon32_diag.rom
RAW_BIN   = $(BUILD_DIR)/dragon32_diag.bin
LD_SCRIPT = link.script

SRCS      = $(SRC_DIR)/hw.c $(SRC_DIR)/ram_test.c $(SRC_DIR)/kbd_test.c $(SRC_DIR)/joy_test.c $(SRC_DIR)/rom_test.c $(SRC_DIR)/pia_test.c $(SRC_DIR)/cass_test.c $(SRC_DIR)/vid_test.c $(SRC_DIR)/snd_test.c $(SRC_DIR)/matrix_test.c $(SRC_DIR)/main.c
ASMS      = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.s,$(SRCS))
OBJS      = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

# Compiler & Assembler flags
# --dragon targets Dragon 32/64; -S outputs assembly for lwasm
CFLAGS    = --dragon -O2 -S -I$(SRC_DIR)
ASFLAGS   = --6809 --format=obj --pragma=forwardrefmax
LDFLAGS   = --format=raw --script=$(LD_SCRIPT)

.PHONY: all clean

all: $(TARGET)

# Pad/truncate final ROM to 8KB (8192 bytes) boundary
$(TARGET): $(RAW_BIN)
	@cp $< $@
	@SIZE=$$(wc -c < $@); \
	PAD=$$(( ( (SIZE + 8191) / 8192 ) * 8192 )); \
	echo "Binary size: $$SIZE bytes -> Padding ROM to $$PAD bytes (8KB boundary)"; \
	truncate -s $$PAD $@

# Link object files into raw binary
$(RAW_BIN): $(OBJS) $(LD_SCRIPT)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

# Assemble .s files into .o object files
$(BUILD_DIR)/%.o: $(BUILD_DIR)/%.s
	$(AS) $(ASFLAGS) -o $@ $<

# Compile .c files into .s assembly files
$(BUILD_DIR)/%.s: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $<
	mv $(notdir $@) $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)

