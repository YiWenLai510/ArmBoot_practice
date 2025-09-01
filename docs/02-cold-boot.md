# Cold Boot Process

## Overview
Cold boot is the complete system startup process from a powered-off state. Every component must be initialized from scratch.

## Cold Boot Flow

### Stage 1: Hardware Reset and Initial Setup
```
Power On → Reset Vector → Initial Stack → Basic Clock Setup
```

#### 1.1 Reset Vector Execution
```assembly
# Reset vector (address 0x00000000 or 0xFFFF0000)
reset_vector:
    b       start_boot      # Branch to actual boot code
    b       undefined_handler
    b       svc_handler
    b       prefetch_handler
    b       data_handler
    b       reserved
    b       irq_handler
    b       fiq_handler
```

#### 1.2 Processor State Setup
```assembly
start_boot:
    # Disable interrupts
    mrs     r0, cpsr
    orr     r0, r0, #0xC0   # Disable FIQ and IRQ
    msr     cpsr, r0
    
    # Set supervisor mode
    bic     r0, r0, #0x1F   # Clear mode bits
    orr     r0, r0, #0x13   # Set supervisor mode
    msr     cpsr, r0
```

#### 1.3 Stack Pointer Initialization
```assembly
    # Set up initial stack (using on-chip SRAM)
    ldr     sp, =SRAM_STACK_TOP
    
    # Different stacks for different modes
    # IRQ stack
    msr     cpsr, #0xD2    # IRQ mode
    ldr     sp, =IRQ_STACK_TOP
    
    # Return to supervisor mode
    msr     cpsr, #0xD3    # Supervisor mode
    ldr     sp, =SVC_STACK_TOP
```

### Stage 2: Essential Hardware Initialization

#### 2.1 Clock System Setup
```c
void init_clocks(void) {
    // Configure main oscillator
    MAIN_OSC->CTRL = OSC_ENABLE | OSC_24MHZ;
    while (!(MAIN_OSC->STATUS & OSC_READY));
    
    // Configure PLL
    PLL->CTRL = PLL_ENABLE | PLL_MUL(50) | PLL_DIV(2); // 24MHz * 50 / 2 = 600MHz
    while (!(PLL->STATUS & PLL_LOCKED));
    
    // Switch to PLL clock
    CLK_MUX->SEL = CLK_SOURCE_PLL;
    
    // Configure peripheral clocks
    PERI_CLK->UART = CPU_CLK / 16;  // UART clock
    PERI_CLK->SPI = CPU_CLK / 8;    // SPI clock
}
```

#### 2.2 Memory Controller Initialization
```c
void init_memory_controller(void) {
    // Configure DDR timing parameters
    DDR_CTRL->TIMING0 = (tRAS << 16) | (tRCD << 8) | tRP;
    DDR_CTRL->TIMING1 = (tWR << 16) | (tRFC << 8) | tRRD;
    
    // Set memory size and width
    DDR_CTRL->CONFIG = DDR_SIZE_512MB | DDR_WIDTH_32BIT | DDR_TYPE_DDR3;
    
    // Initialize DDR PHY
    DDR_PHY->CTRL = PHY_ENABLE | PHY_AUTO_CALIBRATE;
    while (!(DDR_PHY->STATUS & PHY_READY));
    
    // Enable memory controller
    DDR_CTRL->ENABLE = 1;
    while (!(DDR_CTRL->STATUS & DDR_READY));
}
```

#### 2.3 Cache and MMU Setup
```c
void init_cache_mmu(void) {
    // Invalidate all caches
    invalidate_icache_all();
    invalidate_dcache_all();
    
    // Set up MMU page tables
    setup_page_tables();
    
    // Enable MMU and caches
    uint32_t sctlr;
    asm volatile ("mrc p15, 0, %0, c1, c0, 0" : "=r" (sctlr));
    sctlr |= SCTLR_M;   // Enable MMU
    sctlr |= SCTLR_C;   // Enable D-cache
    sctlr |= SCTLR_I;   // Enable I-cache
    asm volatile ("mcr p15, 0, %0, c1, c0, 0" : : "r" (sctlr));
    
    // Data Synchronization Barrier
    asm volatile ("dsb");
    asm volatile ("isb");
}
```

### Stage 3: System Initialization

#### 3.1 Exception Vector Setup
```c
void setup_exception_vectors(void) {
    // Copy exception vectors to final location
    extern uint32_t vector_table_start[];
    extern uint32_t vector_table_end[];
    
    uint32_t *src = vector_table_start;
    uint32_t *dst = (uint32_t *)VECTOR_BASE_ADDR;
    
    while (src < vector_table_end) {
        *dst++ = *src++;
    }
    
    // Set VBAR (Vector Base Address Register)
    asm volatile ("mcr p15, 0, %0, c12, c0, 0" : : "r" (VECTOR_BASE_ADDR));
}
```

#### 3.2 Peripheral Initialization
```c
void init_peripherals(void) {
    // Initialize UART for debug output
    init_uart();
    
    // Initialize GPIO
    init_gpio();
    
    // Initialize interrupt controller
    init_gic();
    
    // Initialize timers
    init_timers();
    
    // Enable global interrupts
    enable_interrupts();
}
```

### Stage 4: Memory Setup and C Runtime

#### 4.1 BSS and Data Section Initialization
```c
void init_c_runtime(void) {
    extern uint32_t __bss_start[];
    extern uint32_t __bss_end[];
    extern uint32_t __data_start[];
    extern uint32_t __data_end[];
    extern uint32_t __data_load_start[];
    
    // Clear BSS section
    uint32_t *bss_ptr = __bss_start;
    while (bss_ptr < __bss_end) {
        *bss_ptr++ = 0;
    }
    
    // Copy initialized data from ROM to RAM
    uint32_t *data_src = __data_load_start;
    uint32_t *data_dst = __data_start;
    while (data_dst < __data_end) {
        *data_dst++ = *data_src++;
    }
}
```

#### 4.2 Heap Setup
```c
void init_heap(void) {
    extern uint32_t __heap_start[];
    extern uint32_t __heap_end[];
    
    heap_init(__heap_start, __heap_end - __heap_start);
}
```

### Stage 5: Boot Validation and Handoff

#### 5.1 Hardware Validation
```c
bool validate_hardware(void) {
    // Test RAM
    if (!memory_test(DDR_BASE, DDR_SIZE)) {
        return false;
    }
    
    // Check critical peripherals
    if (!uart_self_test()) return false;
    if (!timer_self_test()) return false;
    
    return true;
}
```

#### 5.2 Load Next Stage
```c
void load_next_stage(void) {
    // Load bootloader or OS from storage
    if (load_from_flash(BOOTLOADER_ADDR, BOOTLOADER_SIZE)) {
        // Verify checksum/signature
        if (verify_image(BOOTLOADER_ADDR)) {
            // Jump to loaded code
            void (*bootloader)(void) = (void*)BOOTLOADER_ADDR;
            bootloader();
        }
    }
}
```

## Complete Cold Boot Sequence

```c
int main(void) {
    // Stage 1: Basic setup (done in assembly)
    // - Reset vector executed
    // - Stack pointer set
    // - Processor mode configured
    
    // Stage 2: Essential hardware
    init_clocks();
    init_memory_controller();
    init_cache_mmu();
    
    // Stage 3: System initialization
    setup_exception_vectors();
    init_peripherals();
    
    // Stage 4: C runtime
    init_c_runtime();
    init_heap();
    
    // Stage 5: Validation and handoff
    if (!validate_hardware()) {
        panic("Hardware validation failed");
    }
    
    print("Cold boot completed successfully\n");
    
    // Load and execute next stage
    load_next_stage();
    
    // Should never reach here
    while (1);
}
```

## Critical Timing Considerations

### Clock Stabilization
- Oscillators need time to stabilize (typically 1-10ms)
- PLLs need lock time (typically 100-500μs)
- Must wait for ready signals before proceeding

### Memory Controller
- DDR initialization can take several milliseconds
- Training sequences must complete before first access
- Some controllers require specific power-up sequences

### Cache Coherency
- Invalidate caches before enabling
- Ensure proper barriers between MMU setup and cache enable
- Consider multi-core cache coherency if applicable

## Common Pitfalls

### Stack Overflow
- Limited stack space in early boot (on-chip SRAM)
- Deep function calls can overflow stack
- Minimize local variables and recursion

### Memory Access Before Init
- Don't access main RAM before memory controller is ready
- Use only on-chip memory for early boot code
- Be careful with global variables

### Clock Dependencies
- Some peripherals depend on specific clock ratios
- UART baud rate depends on peripheral clock
- Timer frequencies affect system timing

## Debugging Cold Boot Issues

### Hardware Indicators
- Use GPIO to toggle LEDs at different boot stages
- Serial output for progress messages
- Oscilloscope to check clock signals

### Common Failure Points
1. Clock not stabilizing → Check oscillator circuit
2. Memory not responding → Check DDR timing parameters
3. Cache issues → Verify MMU page table setup
4. Stack corruption → Reduce stack usage or increase stack size

## Interview Tips

### Key Concepts to Explain
1. **Sequential Dependencies**: Why each stage must complete before next
2. **Limited Resources**: How to work within constraints
3. **Error Handling**: What to do when things go wrong
4. **Performance**: Why some optimizations matter in boot code

### Sample Questions
- "What happens if the memory controller fails to initialize?"
- "How do you debug a system that doesn't boot?"
- "Why do you need to invalidate caches before enabling them?"
- "What's the difference between physical and virtual addressing during boot?"
