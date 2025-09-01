# ARM Boot Code Project Instructions

## Project Overview
This is an educational ARM boot code project demonstrating Cold Boot and Suspend-to-RAM (STR) implementations for interview preparation. The codebase provides production-quality examples of ARM Cortex-A9 initialization sequences.

## Architecture & Boot Flow
The boot process follows a strict 5-stage sequential architecture:
1. **Reset Vector** (`startup.S:14`) → Exception vectors and processor mode setup
2. **Stack Setup** (`startup.S:44`) → Multi-mode stack initialization in SRAM
3. **Clock Init** (`main.c:43`) → PLL configuration and peripheral clocks
4. **Memory Controller** (`main.c:97`) → DDR3 timing, PHY training, and validation
5. **Cache/MMU** (`main.c:181`) → Page tables, cache invalidation, and enablement

**Critical Dependencies**: Each stage MUST complete successfully before the next. Memory controller initialization is the most complex (timing-critical DDR3 setup) and cannot proceed without stable clocks.

## Memory Layout & Addressing
- **SRAM Region**: `0x40000000-0x4003FFFF` (256KB) - Boot code and initial stacks
- **DDR Region**: `0x80000000-0x9FFFFFFF` (512MB) - Runtime data, heap, STR context
- **Reset Vectors**: Fixed at `0x40000000` per ARM specification
- **Page Tables**: 16KB aligned at `PAGE_TABLE_BASE` for MMU operation

Key insight: Boot code runs from SRAM until DDR is initialized, then data sections relocate to DDR.

## Build System & Cross-Compilation
```bash
# Primary build commands
make cold-boot        # Builds bootloader binary
make str              # Builds STR library
make disassemble      # Generates analysis files
```

**Toolchain**: ARM GCC cross-compiler (`arm-none-eabi-*`) targeting Cortex-A9
**Linker Script**: `boot.lds` defines dual-memory layout (SRAM/DDR split)
**Debug Artifacts**: `build/cold-boot.dis` contains full disassembly for analysis

## Hardware Abstraction Patterns
All hardware access uses typed register structures in `hardware_regs.h`:
```c
// Pattern: Base address + typed struct pointer
#define DDR_CTRL ((ddr_ctrl_regs_t *)DDR_CTRL_BASE)
DDR_CTRL->TIMING0 = (tRAS << 16) | (tRCD << 8) | tRP;
```

**GPIO Access**: Multi-port array pattern: `(*GPIO)[port].register`
**Inline Assembly**: Always use `__asm__ volatile` with explicit constraints for ARM coprocessor operations

## Error Handling & Debug Strategy
- **Boot Stages**: Tracked via `current_boot_stage` enum for progress indication
- **GPIO Debug**: LED patterns indicate failure stages when UART unavailable
- **Timeout Patterns**: All hardware waits include timeout counters with fallback
- **Error Codes**: Negative return values with stage-specific meanings

Example: Clock initialization failure returns `-1` and sets GPIO bit 0 before halting.

## STR (Suspend-to-RAM) Architecture
STR context saved in special `.str_context` section includes:
- CPU registers and MMU state
- Peripheral configurations
- Memory integrity test patterns
- XOR checksum for validation

**Critical**: STR resume must verify context integrity before restoration to prevent corruption-induced crashes.

## Code Modification Guidelines
- **Boot Order**: Never modify stage sequence - dependencies are hardware-enforced
- **Timing**: DDR timing parameters are board-specific; use manufacturer specs
- **Assembly**: ARM assembly uses UAL syntax; avoid deprecated forms
- **Memory Barriers**: Required after MMU/cache changes (`dsb`/`isb` instructions)

## Interview Focus Areas
This codebase demonstrates:
- ARM processor initialization sequences
- Hardware timing dependencies and error recovery
- Memory management (cache coherency, page tables)
- Cross-compilation and embedded debugging techniques

**Key Discussion Points**: Reset vector execution, stack setup rationale, DDR training process, cache invalidation necessity, STR context management.

## Development Workflow
1. Modify source in `examples/cold-boot/` or `examples/str/`
2. Build with `make cold-boot` to verify compilation
3. Analyze with `objdump` tools for instruction-level review
4. Test modifications focus on boot stage isolation and error injection

The codebase serves as a practical reference for ARM boot concepts rather than a runtime system.
