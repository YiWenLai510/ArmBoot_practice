# ARM Boot Code Fundamentals

## What is Boot Code?

Boot code is the first software that runs when a system powers on or resumes from a low-power state. It's responsible for initializing the hardware and preparing the system for the operating system.

## ARM Processor Boot Sequence

### 1. Reset Vector
- When ARM processor powers on or resets, it starts execution from the **reset vector**
- Reset vector is typically at address `0x00000000` or `0xFFFF0000`
- First instruction is usually a branch to the actual boot code

### 2. Processor States
ARM processors can operate in different states:
- **ARM State**: 32-bit instructions
- **Thumb State**: 16-bit instructions (more code density)
- **Jazelle State**: Java bytecode execution (older ARM cores)

### 3. Processor Modes
ARM processors have several operating modes:
- **User Mode**: Normal application execution
- **System Mode**: Privileged mode with user mode registers
- **Supervisor Mode**: OS kernel mode
- **IRQ Mode**: Interrupt handling
- **FIQ Mode**: Fast interrupt handling
- **Abort Mode**: Memory access violations
- **Undefined Mode**: Undefined instruction handling

## Memory Map Concepts

### Physical vs Virtual Addresses
- **Physical Address**: Actual memory location in hardware
- **Virtual Address**: Address used by software (translated by MMU)

### Typical ARM Memory Layout
```
0xFFFF_FFFF ┌─────────────────┐
            │   System ROM    │
0xC000_0000 ├─────────────────┤
            │   Peripherals   │
0x8000_0000 ├─────────────────┤
            │      RAM        │
0x4000_0000 ├─────────────────┤
            │   More Devices  │
0x0000_0000 └─────────────────┘
```

## Cache and MMU Basics

### Cache
- **L1 Cache**: Instruction cache (I-cache) and Data cache (D-cache)
- **L2 Cache**: Unified cache (instructions and data)
- Must be initialized and enabled during boot

### MMU (Memory Management Unit)
- Translates virtual addresses to physical addresses
- Provides memory protection
- Requires page tables to be set up

## Power Management States

### Normal Operation
- All clocks running at full speed
- All peripherals powered and accessible

### Sleep/Suspend States
- **Standby**: CPU stopped, RAM active
- **Suspend-to-RAM (STR)**: RAM in self-refresh, most power domains off
- **Suspend-to-Disk**: Everything powered off, state saved to storage

## Key Hardware Components

### Clock Management
- **PLL (Phase-Locked Loop)**: Generates system clocks
- **Clock Dividers**: Create different clock frequencies
- **Clock Gating**: Turn off clocks to save power

### Reset Management
- **Power-on Reset**: Complete system reset from power off
- **Warm Reset**: Software-initiated reset
- **Watchdog Reset**: Automatic reset on system hang

### Interrupt Controllers
- **GIC (Generic Interrupt Controller)**: ARM's standard interrupt controller
- **NVIC (Nested Vectored Interrupt Controller)**: Cortex-M specific

## Boot Code Responsibilities

### 1. Hardware Initialization
- Configure clocks and PLLs
- Initialize memory controllers
- Set up essential peripherals

### 2. Memory Setup
- Configure RAM timings
- Initialize cache and MMU
- Set up stack and heap

### 3. Security Setup
- Configure secure/non-secure worlds (ARM TrustZone)
- Set up memory protection
- Initialize cryptographic engines

### 4. Handoff Preparation
- Load next stage bootloader or OS
- Set up execution environment
- Transfer control

## Common Challenges

### Timing Dependencies
- Some hardware requires specific timing sequences
- Clock setup must happen in correct order
- Reset de-assertion timing is critical

### Memory Constraints
- Boot code often runs from ROM or small SRAM
- Limited stack space available
- Must be position-independent in some cases

### Debug Difficulties
- Hardware debuggers may not work initially
- Limited visibility into early boot process
- Must rely on hardware indicators (LEDs, serial output)

## Interview Key Points

### Technical Concepts to Remember
1. **Reset Vector**: First instruction executed after reset
2. **Stack Pointer Setup**: Critical for C code execution
3. **Memory Controller Init**: Required before accessing main RAM
4. **Cache Coherency**: Important for multi-core systems
5. **Exception Vectors**: Handling errors during boot

### Common Interview Questions
- "What happens when ARM processor powers on?"
- "How do you debug boot code issues?"
- "What's the difference between cold boot and warm boot?"
- "How do you handle memory before RAM is initialized?"
- "What are the key differences between STR and cold boot?"

## Next Steps
- Study the cold boot process in detail (`02-cold-boot.md`)
- Learn about STR mechanisms (`03-str-process.md`)
- Examine practical code examples
- Practice explaining concepts clearly and concisely
