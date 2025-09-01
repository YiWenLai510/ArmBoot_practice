# ARM Boot Code - Makefile
# Simple makefile for building boot code examples

# Cross-compilation toolchain
CROSS_COMPILE = arm-none-eabi-
CC = $(CROSS_COMPILE)gcc
AS = $(CROSS_COMPILE)as
LD = $(CROSS_COMPILE)ld
OBJCOPY = $(CROSS_COMPILE)objcopy
OBJDUMP = $(CROSS_COMPILE)objdump

# Target CPU and architecture
CPU = cortex-a9
ARCH = armv7-a

# Compiler flags
CFLAGS = -mcpu=$(CPU) -marm -mno-unaligned-access
CFLAGS += -std=c99 -O2 -g -Wall -Wextra
CFLAGS += -ffreestanding -nostdlib -nostartfiles
CFLAGS += -fno-builtin -fno-stack-protector
CFLAGS += -I.

# Assembler flags
ASFLAGS = -mcpu=$(CPU) -g

# Linker flags
LDFLAGS = -T boot.lds

# Memory layout
RAM_BASE = 0x80000000
SRAM_BASE = 0x40000000

# Build directories
BUILD_DIR = build
COLD_BOOT_DIR = examples/cold-boot
STR_DIR = examples/str

# Source files
COLD_BOOT_SRCS = $(COLD_BOOT_DIR)/startup.S $(COLD_BOOT_DIR)/main.c
STR_SRCS = $(STR_DIR)/str_manager.c

# Object files
COLD_BOOT_OBJS = $(BUILD_DIR)/startup.o $(BUILD_DIR)/main.o
STR_OBJS = $(BUILD_DIR)/str_manager.o

# Targets
.PHONY: all clean cold-boot str help

all: cold-boot str

help:
	@echo "ARM Boot Code Build System"
	@echo ""
	@echo "Targets:"
	@echo "  all        - Build all examples"
	@echo "  cold-boot  - Build cold boot example"
	@echo "  str        - Build STR example (library)"
	@echo "  clean      - Clean build files"
	@echo "  help       - Show this help"
	@echo ""
	@echo "Tools required:"
	@echo "  - ARM cross-compiler (arm-none-eabi-gcc)"
	@echo "  - Make"
	@echo ""

cold-boot: $(BUILD_DIR)/cold-boot.bin $(BUILD_DIR)/cold-boot.elf

str: $(BUILD_DIR)/str_manager.a

# Create build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Cold boot binary
$(BUILD_DIR)/cold-boot.bin: $(BUILD_DIR)/cold-boot.elf
	$(OBJCOPY) -O binary $< $@
	@echo "Cold boot binary created: $@"
	@echo "Size: $$(wc -c < $@) bytes"

# Cold boot ELF
$(BUILD_DIR)/cold-boot.elf: $(COLD_BOOT_OBJS) boot.lds | $(BUILD_DIR)
	$(LD) $(LDFLAGS) -o $@ $(COLD_BOOT_OBJS)
	$(OBJDUMP) -D $@ > $(BUILD_DIR)/cold-boot.dis
	@echo "Cold boot ELF created: $@"

# STR library
$(BUILD_DIR)/str_manager.a: $(STR_OBJS) | $(BUILD_DIR)
	$(AR) rcs $@ $(STR_OBJS)
	@echo "STR library created: $@"

# Compile C files
$(BUILD_DIR)/main.o: cold-boot/main.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/str_manager.o: str/str_manager.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Compile assembly files
$(BUILD_DIR)/startup.o: cold-boot/startup.S | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

# Generate linker script
boot.lds:
	@echo "/* ARM Boot Code Linker Script */" > $@
	@echo "ENTRY(reset_handler)" >> $@
	@echo "" >> $@
	@echo "MEMORY {" >> $@
	@echo "    SRAM (rwx) : ORIGIN = $(SRAM_BASE), LENGTH = 256K" >> $@
	@echo "    DDR (rwx)  : ORIGIN = $(RAM_BASE), LENGTH = 512M" >> $@
	@echo "}" >> $@
	@echo "" >> $@
	@echo "SECTIONS {" >> $@
	@echo "    . = $(SRAM_BASE);" >> $@
	@echo "    .vectors : {" >> $@
	@echo "        *(.vectors)" >> $@
	@echo "    } > SRAM" >> $@
	@echo "" >> $@
	@echo "    .text : {" >> $@
	@echo "        *(.text)" >> $@
	@echo "        *(.text.*)" >> $@
	@echo "        *(.rodata)" >> $@
	@echo "        *(.rodata.*)" >> $@
	@echo "    } > SRAM" >> $@
	@echo "" >> $@
	@echo "    . = $(RAM_BASE);" >> $@
	@echo "    .data : {" >> $@
	@echo "        __data_start = .;" >> $@
	@echo "        *(.data)" >> $@
	@echo "        *(.data.*)" >> $@
	@echo "        __data_end = .;" >> $@
	@echo "    } > DDR AT > SRAM" >> $@
	@echo "    __data_load_start = LOADADDR(.data);" >> $@
	@echo "" >> $@
	@echo "    .bss : {" >> $@
	@echo "        __bss_start = .;" >> $@
	@echo "        *(.bss)" >> $@
	@echo "        *(.bss.*)" >> $@
	@echo "        *(COMMON)" >> $@
	@echo "        __bss_end = .;" >> $@
	@echo "    } > DDR" >> $@
	@echo "" >> $@
	@echo "    .str_context : {" >> $@
	@echo "        *(.str_context)" >> $@
	@echo "    } > DDR" >> $@
	@echo "" >> $@
	@echo "    .heap : {" >> $@
	@echo "        __heap_start = .;" >> $@
	@echo "        . = . + 1M;" >> $@
	@echo "        __heap_end = .;" >> $@
	@echo "    } > DDR" >> $@
	@echo "}" >> $@

# Clean build files
clean:
	rm -rf $(BUILD_DIR)
	rm -f boot.lds
	@echo "Build files cleaned"

# Additional utility targets
disassemble: $(BUILD_DIR)/cold-boot.elf
	$(OBJDUMP) -D $< > $(BUILD_DIR)/cold-boot.dis
	@echo "Disassembly saved to $(BUILD_DIR)/cold-boot.dis"

size: $(BUILD_DIR)/cold-boot.elf
	$(CROSS_COMPILE)size $<

symbols: $(BUILD_DIR)/cold-boot.elf
	$(CROSS_COMPILE)nm $< | sort > $(BUILD_DIR)/symbols.txt
	@echo "Symbol table saved to $(BUILD_DIR)/symbols.txt"

# Check if cross-compiler is available
check-tools:
	@which $(CC) > /dev/null || (echo "Error: $(CC) not found. Please install ARM cross-compiler." && exit 1)
	@echo "Tools check passed"

.PHONY: disassemble size symbols check-tools
