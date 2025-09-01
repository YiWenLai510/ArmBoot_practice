# Suspend-to-RAM (STR) Process

## Overview
STR is a power management feature where the system saves its state to RAM and powers down most components while keeping RAM in self-refresh mode. The system can then quickly resume to its previous state.

## STR vs Cold Boot Comparison

| Aspect | Cold Boot | STR Resume |
|--------|-----------|------------|
| RAM State | Uninitialized | Preserved |
| CPU Context | Clean | Restored |
| Peripheral State | Default | Restored |
| Boot Time | 5-30 seconds | 0.5-3 seconds |
| Power Consumption | Full | ~10-50mW |

## STR Suspend Process

### Stage 1: Prepare for Suspend

#### 1.1 Save System State
```c
typedef struct {
    uint32_t cpu_registers[16];
    uint32_t cpsr;
    uint32_t ttbr0;          // Page table base
    uint32_t ttbr1;
    uint32_t ttbcr;          // Translation table control
    uint32_t sctlr;          // System control register
    uint32_t vbar;           // Vector base address
    uint32_t peripheral_states[MAX_PERIPHERALS];
    uint32_t checksum;
} suspend_context_t;

suspend_context_t *suspend_ctx;

void save_cpu_context(void) {
    // Save general purpose registers
    asm volatile (
        "stm %0, {r0-r15}\n"
        : : "r" (suspend_ctx->cpu_registers)
        : "memory"
    );
    
    // Save status register
    asm volatile ("mrs %0, cpsr" : "=r" (suspend_ctx->cpsr));
    
    // Save MMU configuration
    asm volatile ("mrc p15, 0, %0, c2, c0, 0" : "=r" (suspend_ctx->ttbr0));
    asm volatile ("mrc p15, 0, %0, c2, c0, 1" : "=r" (suspend_ctx->ttbr1));
    asm volatile ("mrc p15, 0, %0, c2, c0, 2" : "=r" (suspend_ctx->ttbcr));
    asm volatile ("mrc p15, 0, %0, c1, c0, 0" : "=r" (suspend_ctx->sctlr));
    asm volatile ("mrc p15, 0, %0, c12, c0, 0" : "=r" (suspend_ctx->vbar));
}
```

#### 1.2 Save Peripheral States
```c
void save_peripheral_states(void) {
    // Save interrupt controller state
    suspend_ctx->peripheral_states[GIC_OFFSET] = GIC->CTRL;
    
    // Save each interrupt enable state
    for (int i = 0; i < NUM_IRQ_REGS; i++) {
        suspend_ctx->peripheral_states[GIC_ENABLE_OFFSET + i] = GIC->ENABLE[i];
        suspend_ctx->peripheral_states[GIC_PRIORITY_OFFSET + i] = GIC->PRIORITY[i];
    }
    
    // Save UART configuration
    suspend_ctx->peripheral_states[UART_OFFSET] = UART->CTRL;
    suspend_ctx->peripheral_states[UART_BAUD_OFFSET] = UART->BAUD;
    
    // Save GPIO states
    for (int port = 0; port < NUM_GPIO_PORTS; port++) {
        suspend_ctx->peripheral_states[GPIO_OFFSET + port] = GPIO[port]->DIR;
        suspend_ctx->peripheral_states[GPIO_DATA_OFFSET + port] = GPIO[port]->DATA;
    }
    
    // Save timer states
    suspend_ctx->peripheral_states[TIMER_OFFSET] = TIMER->CTRL;
    suspend_ctx->peripheral_states[TIMER_RELOAD_OFFSET] = TIMER->RELOAD;
}
```

#### 1.3 Calculate Checksum
```c
void calculate_suspend_checksum(void) {
    uint32_t checksum = 0;
    uint32_t *ptr = (uint32_t *)suspend_ctx;
    int size = sizeof(suspend_context_t) - sizeof(uint32_t); // Exclude checksum field
    
    for (int i = 0; i < size / 4; i++) {
        checksum ^= ptr[i];
    }
    
    suspend_ctx->checksum = checksum;
}
```

### Stage 2: Prepare Hardware for Suspend

#### 2.1 Disable Non-Essential Peripherals
```c
void disable_peripherals_for_suspend(void) {
    // Disable UART
    UART->CTRL &= ~UART_ENABLE;
    
    // Disable SPI
    SPI->CTRL = 0;
    
    // Disable unused GPIO
    for (int port = 0; port < NUM_GPIO_PORTS; port++) {
        GPIO[port]->POWER_CTRL = GPIO_POWER_DOWN;
    }
    
    // Keep only wakeup sources active
    // Keep RTC active for wakeup timer
    RTC->CTRL |= RTC_WAKEUP_ENABLE;
    
    // Keep GPIO for power button wakeup
    GPIO[POWER_BUTTON_PORT]->WAKEUP_ENABLE = (1 << POWER_BUTTON_PIN);
}
```

#### 2.2 Configure Wakeup Sources
```c
void configure_wakeup_sources(void) {
    // Enable RTC wakeup
    RTC->WAKEUP_TIME = RTC->CURRENT_TIME + WAKEUP_TIMEOUT;
    RTC->INTERRUPT_ENABLE |= RTC_WAKEUP_IRQ;
    
    // Enable GPIO wakeup for power button
    GPIO[POWER_BUTTON_PORT]->IRQ_TYPE = GPIO_IRQ_FALLING_EDGE;
    GPIO[POWER_BUTTON_PORT]->IRQ_ENABLE = (1 << POWER_BUTTON_PIN);
    
    // Enable USB wakeup
    USB->POWER_CTRL |= USB_WAKEUP_ENABLE;
    
    // Configure power management unit
    PMU->WAKEUP_SOURCES = PMU_RTC_WAKEUP | PMU_GPIO_WAKEUP | PMU_USB_WAKEUP;
}
```

#### 2.3 Put RAM in Self-Refresh
```c
void enter_ram_self_refresh(void) {
    // Flush all caches to ensure data is in RAM
    flush_dcache_all();
    
    // Disable caches
    uint32_t sctlr;
    asm volatile ("mrc p15, 0, %0, c1, c0, 0" : "=r" (sctlr));
    sctlr &= ~(SCTLR_C | SCTLR_I);  // Disable D-cache and I-cache
    asm volatile ("mcr p15, 0, %0, c1, c0, 0" : : "r" (sctlr));
    
    // Put DDR in self-refresh mode
    DDR_CTRL->SELF_REFRESH = DDR_ENTER_SELF_REFRESH;
    while (!(DDR_CTRL->STATUS & DDR_SELF_REFRESH_ACTIVE));
    
    // Reduce DDR voltage to minimum for data retention
    PMU->DDR_VOLTAGE = PMU_DDR_RETENTION_VOLTAGE;
}
```

### Stage 3: Final Suspend Sequence

#### 3.1 CPU Power Down
```c
void suspend_cpu(void) {
    // Disable all interrupts except wakeup sources
    GIC->ENABLE_CLEAR_ALL = 0xFFFFFFFF;
    
    // Enable only wakeup interrupts
    GIC->ENABLE_SET[RTC_IRQ / 32] = (1 << (RTC_IRQ % 32));
    GIC->ENABLE_SET[GPIO_IRQ / 32] = (1 << (GPIO_IRQ % 32));
    
    // Set CPU to low power mode
    PMU->CPU_POWER_CTRL = PMU_CPU_SUSPEND;
    
    // Execute WFI (Wait For Interrupt) instruction
    asm volatile ("wfi");
    
    // Execution resumes here on wakeup interrupt
}
```

## STR Resume Process

### Stage 1: Wakeup Detection and Initial Recovery

#### 1.1 Resume Entry Point
```assembly
# This code runs from the wakeup interrupt handler
resume_entry:
    # Disable interrupts immediately
    mrs     r0, cpsr
    orr     r0, r0, #0xC0
    msr     cpsr, r0
    
    # Check if this is a wakeup from STR
    ldr     r0, =PMU_BASE
    ldr     r1, [r0, #PMU_WAKEUP_STATUS]
    tst     r1, #PMU_STR_WAKEUP
    beq     normal_irq_handler
    
    # This is STR wakeup, proceed with resume
    b       str_resume_handler
```

#### 1.2 Basic Hardware Recovery
```c
void str_resume_handler(void) {
    // Restore CPU power mode
    PMU->CPU_POWER_CTRL = PMU_CPU_ACTIVE;
    
    // Restore basic clocks (minimal setup)
    restore_essential_clocks();
    
    // Exit RAM self-refresh mode
    exit_ram_self_refresh();
    
    // Verify suspend context integrity
    if (!verify_suspend_context()) {
        // Context corrupted, fall back to cold boot
        cold_boot_recovery();
        return;
    }
    
    // Continue with context restoration
    restore_system_context();
}
```

### Stage 2: RAM and Context Verification

#### 2.1 Exit Self-Refresh Mode
```c
void exit_ram_self_refresh(void) {
    // Restore DDR voltage
    PMU->DDR_VOLTAGE = PMU_DDR_NORMAL_VOLTAGE;
    
    // Wait for voltage to stabilize
    udelay(100);
    
    // Exit self-refresh mode
    DDR_CTRL->SELF_REFRESH = DDR_EXIT_SELF_REFRESH;
    while (DDR_CTRL->STATUS & DDR_SELF_REFRESH_ACTIVE);
    
    // Re-enable DDR controller
    DDR_CTRL->ENABLE = 1;
    while (!(DDR_CTRL->STATUS & DDR_READY));
}
```

#### 2.2 Context Verification
```c
bool verify_suspend_context(void) {
    uint32_t calculated_checksum = 0;
    uint32_t *ptr = (uint32_t *)suspend_ctx;
    int size = sizeof(suspend_context_t) - sizeof(uint32_t);
    
    // Calculate checksum
    for (int i = 0; i < size / 4; i++) {
        calculated_checksum ^= ptr[i];
    }
    
    // Verify integrity
    if (calculated_checksum != suspend_ctx->checksum) {
        return false;
    }
    
    // Additional RAM integrity check
    return memory_integrity_test();
}

bool memory_integrity_test(void) {
    // Test specific memory locations for data retention
    uint32_t test_patterns[] = {0x5555AAAA, 0xAAAA5555, 0xFF00FF00, 0x00FF00FF};
    volatile uint32_t *test_addr = (uint32_t *)(RAM_BASE + RAM_SIZE - 1024);
    
    for (int i = 0; i < sizeof(test_patterns)/sizeof(uint32_t); i++) {
        if (test_addr[i] != test_patterns[i]) {
            return false;
        }
    }
    return true;
}
```

### Stage 3: System Context Restoration

#### 3.1 Restore CPU State
```c
void restore_cpu_context(void) {
    // Restore MMU configuration first
    asm volatile ("mcr p15, 0, %0, c2, c0, 0" : : "r" (suspend_ctx->ttbr0));
    asm volatile ("mcr p15, 0, %0, c2, c0, 1" : : "r" (suspend_ctx->ttbr1));
    asm volatile ("mcr p15, 0, %0, c2, c0, 2" : : "r" (suspend_ctx->ttbcr));
    asm volatile ("mcr p15, 0, %0, c12, c0, 0" : : "r" (suspend_ctx->vbar));
    
    // Restore system control register (enables MMU and caches)
    asm volatile ("mcr p15, 0, %0, c1, c0, 0" : : "r" (suspend_ctx->sctlr));
    
    // Data synchronization barriers
    asm volatile ("dsb");
    asm volatile ("isb");
    
    // Restore general purpose registers (done in assembly)
    restore_gp_registers();
}

void restore_gp_registers(void) {
    asm volatile (
        "ldm %0, {r0-r14}\n"    // Restore r0-r14
        "msr cpsr, %1\n"        // Restore status register
        : : "r" (suspend_ctx->cpu_registers), 
            "r" (suspend_ctx->cpsr)
        : "memory"
    );
}
```

#### 3.2 Restore Peripheral States
```c
void restore_peripheral_states(void) {
    // Restore interrupt controller
    GIC->CTRL = suspend_ctx->peripheral_states[GIC_OFFSET];
    
    for (int i = 0; i < NUM_IRQ_REGS; i++) {
        GIC->ENABLE[i] = suspend_ctx->peripheral_states[GIC_ENABLE_OFFSET + i];
        GIC->PRIORITY[i] = suspend_ctx->peripheral_states[GIC_PRIORITY_OFFSET + i];
    }
    
    // Restore UART
    UART->BAUD = suspend_ctx->peripheral_states[UART_BAUD_OFFSET];
    UART->CTRL = suspend_ctx->peripheral_states[UART_OFFSET];
    
    // Restore GPIO states
    for (int port = 0; port < NUM_GPIO_PORTS; port++) {
        GPIO[port]->DIR = suspend_ctx->peripheral_states[GPIO_OFFSET + port];
        GPIO[port]->DATA = suspend_ctx->peripheral_states[GPIO_DATA_OFFSET + port];
        GPIO[port]->POWER_CTRL = GPIO_POWER_NORMAL;
    }
    
    // Restore timer
    TIMER->RELOAD = suspend_ctx->peripheral_states[TIMER_RELOAD_OFFSET];
    TIMER->CTRL = suspend_ctx->peripheral_states[TIMER_OFFSET];
}
```

### Stage 4: Resume Completion

#### 4.1 Re-enable System Services
```c
void complete_str_resume(void) {
    // Clear wakeup interrupt sources
    RTC->INTERRUPT_CLEAR = RTC_WAKEUP_IRQ;
    GPIO[POWER_BUTTON_PORT]->IRQ_CLEAR = (1 << POWER_BUTTON_PIN);
    
    // Re-enable all necessary interrupts
    enable_interrupts();
    
    // Notify system that resume is complete
    PMU->WAKEUP_STATUS = PMU_WAKEUP_COMPLETE;
    
    // Return to normal execution
    // The restored program counter will continue from where suspend occurred
    return;
}
```

## STR State Machine

```
                    Normal Operation
                           |
                           | (Suspend Request)
                           v
                    Save CPU Context ----+
                           |             |
                           v             | (Error)
                    Save Peripheral      |
                        States           |
                           |             |
                           v             |
                    Configure Wakeup    |
                        Sources          |
                           |             |
                           v             |
                     Enter STR Mode ----+
                           |
                           | (Wakeup Event)
                           v
                    Verify Context -----+
                           |            |
                           v            | (Corrupted)
                   Restore CPU State   |
                           |            |
                           v            |
                 Restore Peripherals    |
                           |            v
                           v      Cold Boot Recovery
                   Resume Complete
                           |
                           v
                    Normal Operation
```

## Performance Considerations

### Suspend Time Optimization
- **Minimize Context Size**: Only save essential state
- **Parallel Operations**: Save CPU and peripheral states concurrently
- **Cache Management**: Efficient cache flushing strategies

### Resume Time Optimization
- **Critical Path**: Prioritize essential hardware restoration
- **Lazy Restoration**: Restore some peripherals on first use
- **Verification Speed**: Fast integrity checks

## Common STR Issues

### Data Corruption
- **RAM Retention**: Insufficient voltage during suspend
- **Timing Issues**: Premature power switching
- **EMI**: Electromagnetic interference affecting RAM

### Resume Failures
- **Clock Problems**: PLL not locking on resume
- **Peripheral Issues**: Hardware not responding properly
- **Context Corruption**: Invalid saved state

### Power Consumption
- **Leakage Current**: Components not fully powered down
- **RAM Refresh**: Inefficient self-refresh settings
- **Wakeup Sources**: Unnecessary wake events

## Interview Focus Areas

### Technical Deep Dive
1. **Context Switching**: CPU and system state management
2. **Memory Retention**: RAM self-refresh and data integrity
3. **Power Management**: Voltage domains and power sequencing
4. **Error Recovery**: Handling corruption and fallback mechanisms

### Common Questions
- "How do you ensure data integrity during STR?"
- "What happens if the system can't resume from STR?"
- "How do you minimize STR suspend/resume time?"
- "What are the main differences between STR and hibernation?"
- "How do you debug STR resume issues?"

### Best Practices
1. Always verify context integrity before restoration
2. Have fallback to cold boot if STR fails
3. Minimize the critical resume path
4. Test STR extensively under various conditions
5. Implement comprehensive error logging
