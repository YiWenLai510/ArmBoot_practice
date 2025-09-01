/*
 * STR (Suspend-to-RAM) Implementation Example
 * Demonstrates key concepts for interview preparation
 */

#include <stdint.h>
#include <stdbool.h>
#include "hardware_regs.h"

// Maximum number of peripherals we can save state for
#define MAX_PERIPHERAL_REGS 64

// STR context structure - saved to RAM before suspend
typedef struct {
    // CPU context
    uint32_t cpu_registers[16];     // r0-r15 (including SP, LR, PC)
    uint32_t cpsr;                  // Current Program Status Register
    uint32_t spsr[5];               // Saved PSR for each mode
    
    // MMU context
    uint32_t ttbr0;                 // Translation Table Base Register 0
    uint32_t ttbr1;                 // Translation Table Base Register 1
    uint32_t ttbcr;                 // Translation Table Base Control
    uint32_t dacr;                  // Domain Access Control Register
    uint32_t sctlr;                 // System Control Register
    uint32_t vbar;                  // Vector Base Address Register
    
    // Cache context
    uint32_t actlr;                 // Auxiliary Control Register
    
    // Interrupt controller context
    uint32_t gic_dist_ctrl;
    uint32_t gic_cpu_ctrl;
    uint32_t gic_priority_mask;
    uint32_t gic_enable_regs[32];   // Interrupt enable registers
    uint32_t gic_priority_regs[64]; // Priority registers
    
    // Peripheral context (simplified - real implementation would be larger)
    struct {
        uint32_t base_addr;
        uint32_t reg_values[8];     // Save up to 8 registers per peripheral
    } peripheral_ctx[MAX_PERIPHERAL_REGS];
    
    // Memory test patterns for integrity check
    uint32_t memory_test_patterns[16];
    uint32_t memory_test_addresses[16];
    
    // Context validation
    uint32_t magic_number;          // 0xDEADBEEF - sanity check
    uint32_t checksum;              // XOR checksum of all data
    uint32_t context_size;          // Size of this structure
    uint32_t cpu_id;                // CPU identification
} str_context_t;

// Global STR context - stored in special RAM section that survives suspend
static str_context_t __attribute__((section(".str_context"))) str_context;

// STR state tracking
typedef enum {
    STR_STATE_NORMAL = 0,
    STR_STATE_SUSPENDING,
    STR_STATE_SUSPENDED,
    STR_STATE_RESUMING,
    STR_STATE_RESUME_FAILED
} str_state_t;

static volatile str_state_t str_current_state = STR_STATE_NORMAL;

/*
 * Save CPU context before suspend
 */
static void str_save_cpu_context(void)
{
    // Save current processor state
    asm volatile ("mrs %0, cpsr" : "=r" (str_context.cpsr));
    
    // Save MMU registers
    asm volatile ("mrc p15, 0, %0, c2, c0, 0" : "=r" (str_context.ttbr0));
    asm volatile ("mrc p15, 0, %0, c2, c0, 1" : "=r" (str_context.ttbr1));
    asm volatile ("mrc p15, 0, %0, c2, c0, 2" : "=r" (str_context.ttbcr));
    asm volatile ("mrc p15, 0, %0, c3, c0, 0" : "=r" (str_context.dacr));
    asm volatile ("mrc p15, 0, %0, c1, c0, 0" : "=r" (str_context.sctlr));
    asm volatile ("mrc p15, 0, %0, c12, c0, 0" : "=r" (str_context.vbar));
    asm volatile ("mrc p15, 0, %0, c1, c0, 1" : "=r" (str_context.actlr));
    
    // Get CPU ID for validation
    asm volatile ("mrc p15, 0, %0, c0, c0, 0" : "=r" (str_context.cpu_id));
    
    // Note: General purpose registers (r0-r15) are saved in assembly
    // during the actual suspend sequence
}

/*
 * Save interrupt controller state
 */
static void str_save_gic_context(void)
{
    // Save distributor control
    str_context.gic_dist_ctrl = GIC_DIST->CTRL;
    
    // Save CPU interface control
    str_context.gic_cpu_ctrl = GIC_CPU->CTRL;
    str_context.gic_priority_mask = GIC_CPU->PRIORITY_MASK;
    
    // Save interrupt enable states
    for (int i = 0; i < 32; i++) {
        str_context.gic_enable_regs[i] = GIC_DIST->ENABLE_SET[i];
    }
    
    // Save interrupt priorities
    for (int i = 0; i < 64; i++) {
        str_context.gic_priority_regs[i] = GIC_DIST->PRIORITY[i];
    }
}

/*
 * Save essential peripheral states
 */
static void str_save_peripheral_context(void)
{
    int ctx_idx = 0;
    
    // Save UART state
    str_context.peripheral_ctx[ctx_idx].base_addr = UART_BASE;
    str_context.peripheral_ctx[ctx_idx].reg_values[0] = UART->CTRL;
    str_context.peripheral_ctx[ctx_idx].reg_values[1] = UART->BAUD;
    str_context.peripheral_ctx[ctx_idx].reg_values[2] = UART->FIFO_CTRL;
    ctx_idx++;
    
    // Save GPIO state
    for (int port = 0; port < NUM_GPIO_PORTS && ctx_idx < MAX_PERIPHERAL_REGS; port++) {
        str_context.peripheral_ctx[ctx_idx].base_addr = GPIO_BASE + (port * GPIO_PORT_SIZE);
        str_context.peripheral_ctx[ctx_idx].reg_values[0] = GPIO[port]->DIR;
        str_context.peripheral_ctx[ctx_idx].reg_values[1] = GPIO[port]->DATA;
        str_context.peripheral_ctx[ctx_idx].reg_values[2] = GPIO[port]->PULLUP;
        str_context.peripheral_ctx[ctx_idx].reg_values[3] = GPIO[port]->PULLDOWN;
        ctx_idx++;
    }
    
    // Save timer state
    str_context.peripheral_ctx[ctx_idx].base_addr = TIMER_BASE;
    str_context.peripheral_ctx[ctx_idx].reg_values[0] = TIMER->CTRL;
    str_context.peripheral_ctx[ctx_idx].reg_values[1] = TIMER->RELOAD;
    str_context.peripheral_ctx[ctx_idx].reg_values[2] = TIMER->CURRENT;
    ctx_idx++;
    
    // Mark end of peripheral context
    if (ctx_idx < MAX_PERIPHERAL_REGS) {
        str_context.peripheral_ctx[ctx_idx].base_addr = 0;
    }
}

/*
 * Set up memory test patterns for integrity checking
 */
static void str_setup_memory_test(void)
{
    // Use pseudo-random test patterns
    uint32_t patterns[] = {
        0x55555555, 0xAAAAAAAA, 0x33333333, 0xCCCCCCCC,
        0x0F0F0F0F, 0xF0F0F0F0, 0x00FF00FF, 0xFF00FF00,
        0x12345678, 0x87654321, 0xDEADBEEF, 0xCAFEBABE,
        0x01234567, 0x76543210, 0xFEDCBA98, 0x89ABCDEF
    };
    
    // Store patterns at various memory locations
    for (int i = 0; i < 16; i++) {
        str_context.memory_test_patterns[i] = patterns[i];
        // Use addresses spread across memory space
        str_context.memory_test_addresses[i] = DDR_BASE + (i * (DDR_SIZE / 16));
        
        // Write pattern to memory
        volatile uint32_t *addr = (uint32_t *)str_context.memory_test_addresses[i];
        *addr = patterns[i];
    }
}

/*
 * Calculate and store context checksum
 */
static void str_calculate_checksum(void)
{
    str_context.magic_number = 0xDEADBEEF;
    str_context.context_size = sizeof(str_context_t);
    
    uint32_t checksum = 0;
    uint32_t *ptr = (uint32_t *)&str_context;
    int words = (sizeof(str_context_t) - sizeof(uint32_t)) / 4; // Exclude checksum itself
    
    for (int i = 0; i < words; i++) {
        checksum ^= ptr[i];
    }
    
    str_context.checksum = checksum;
}

/*
 * Configure wakeup sources before suspend
 */
static void str_configure_wakeup_sources(void)
{
    // Enable RTC wakeup alarm
    RTC->ALARM_TIME = RTC->CURRENT_TIME + (10 * 60); // Wake up in 10 minutes
    RTC->CTRL |= RTC_ALARM_ENABLE | RTC_ALARM_IRQ_ENABLE;
    
    // Enable GPIO wakeup on power button
    GPIO[POWER_BUTTON_PORT]->WAKEUP_ENABLE = (1 << POWER_BUTTON_PIN);
    GPIO[POWER_BUTTON_PORT]->IRQ_TYPE = GPIO_IRQ_FALLING_EDGE;
    
    // Enable USB wakeup
    USB->POWER_CTRL |= USB_REMOTE_WAKEUP_ENABLE;
    
    // Enable Ethernet wakeup on magic packet
    ETH->WAKEUP_CTRL |= ETH_MAGIC_PACKET_WAKEUP;
    
    // Configure power management unit with wakeup sources
    PMU->WAKEUP_ENABLE = PMU_RTC_WAKEUP | PMU_GPIO_WAKEUP | 
                         PMU_USB_WAKEUP | PMU_ETH_WAKEUP;
}

/*
 * Put system into suspend mode
 */
static int str_enter_suspend_mode(void)
{
    str_current_state = STR_STATE_SUSPENDING;
    
    // Disable non-essential interrupts
    for (int i = 0; i < 32; i++) {
        GIC_DIST->ENABLE_CLEAR[i] = 0xFFFFFFFF;
    }
    
    // Enable only wakeup interrupts
    GIC_DIST->ENABLE_SET[RTC_IRQ / 32] |= (1 << (RTC_IRQ % 32));
    GIC_DIST->ENABLE_SET[GPIO_WAKEUP_IRQ / 32] |= (1 << (GPIO_WAKEUP_IRQ % 32));
    GIC_DIST->ENABLE_SET[USB_WAKEUP_IRQ / 32] |= (1 << (USB_WAKEUP_IRQ % 32));
    
    // Flush all caches to ensure data is in RAM
    asm volatile (
        "mov r0, #0\n"
        "mcr p15, 0, r0, c7, c10, 0\n"  // Clean entire D-cache
        "mcr p15, 0, r0, c7, c10, 4\n"  // Data synchronization barrier
        : : : "r0"
    );
    
    // Disable caches before suspend
    uint32_t sctlr;
    asm volatile ("mrc p15, 0, %0, c1, c0, 0" : "=r" (sctlr));
    sctlr &= ~((1 << 2) | (1 << 12)); // Disable D-cache and I-cache
    asm volatile ("mcr p15, 0, %0, c1, c0, 0" : : "r" (sctlr));
    
    // Put DDR in self-refresh mode
    DDR_CTRL->SELF_REFRESH = DDR_ENTER_SELF_REFRESH;
    while (!(DDR_CTRL->STATUS & DDR_SELF_REFRESH_ACTIVE));
    
    // Reduce DDR power to retention level
    PMU->DDR_POWER = PMU_DDR_RETENTION_MODE;
    
    // Power down non-essential domains
    PMU->POWER_DOMAIN_CTRL |= PMU_POWER_DOWN_GPU | PMU_POWER_DOWN_VIDEO;
    
    // Set CPU to suspend mode
    str_current_state = STR_STATE_SUSPENDED;
    PMU->CPU_POWER_CTRL = PMU_CPU_SUSPEND_MODE;
    
    // Execute WFI - CPU will halt here until wakeup interrupt
    asm volatile ("wfi");
    
    // Execution resumes here on wakeup
    return 0;
}

/*
 * Main STR suspend function - called by system power management
 */
int str_suspend_system(void)
{
    // Save all system context
    str_save_cpu_context();
    str_save_gic_context();
    str_save_peripheral_context();
    str_setup_memory_test();
    str_calculate_checksum();
    
    // Configure wakeup sources
    str_configure_wakeup_sources();
    
    // Enter suspend mode
    return str_enter_suspend_mode();
}

/*
 * Verify context integrity after resume
 */
static bool str_verify_context_integrity(void)
{
    // Check magic number
    if (str_context.magic_number != 0xDEADBEEF) {
        return false;
    }
    
    // Check structure size
    if (str_context.context_size != sizeof(str_context_t)) {
        return false;
    }
    
    // Verify checksum
    uint32_t checksum = 0;
    uint32_t *ptr = (uint32_t *)&str_context;
    int words = (sizeof(str_context_t) - sizeof(uint32_t)) / 4;
    
    for (int i = 0; i < words; i++) {
        checksum ^= ptr[i];
    }
    
    if (checksum != str_context.checksum) {
        return false;
    }
    
    // Check memory test patterns
    for (int i = 0; i < 16; i++) {
        volatile uint32_t *addr = (uint32_t *)str_context.memory_test_addresses[i];
        if (*addr != str_context.memory_test_patterns[i]) {
            return false;
        }
    }
    
    return true;
}

/*
 * Restore CPU context after resume
 */
static void str_restore_cpu_context(void)
{
    // Restore MMU configuration
    asm volatile ("mcr p15, 0, %0, c2, c0, 0" : : "r" (str_context.ttbr0));
    asm volatile ("mcr p15, 0, %0, c2, c0, 1" : : "r" (str_context.ttbr1));
    asm volatile ("mcr p15, 0, %0, c2, c0, 2" : : "r" (str_context.ttbcr));
    asm volatile ("mcr p15, 0, %0, c3, c0, 0" : : "r" (str_context.dacr));
    asm volatile ("mcr p15, 0, %0, c12, c0, 0" : : "r" (str_context.vbar));
    asm volatile ("mcr p15, 0, %0, c1, c0, 1" : : "r" (str_context.actlr));
    
    // Restore system control register (enables MMU and caches)
    asm volatile ("mcr p15, 0, %0, c1, c0, 0" : : "r" (str_context.sctlr));
    
    // Memory barriers
    asm volatile ("dsb");
    asm volatile ("isb");
}

/*
 * Restore interrupt controller state
 */
static void str_restore_gic_context(void)
{
    // Restore interrupt priorities
    for (int i = 0; i < 64; i++) {
        GIC_DIST->PRIORITY[i] = str_context.gic_priority_regs[i];
    }
    
    // Restore interrupt enables
    for (int i = 0; i < 32; i++) {
        GIC_DIST->ENABLE_SET[i] = str_context.gic_enable_regs[i];
    }
    
    // Restore CPU interface
    GIC_CPU->PRIORITY_MASK = str_context.gic_priority_mask;
    GIC_CPU->CTRL = str_context.gic_cpu_ctrl;
    
    // Restore distributor control
    GIC_DIST->CTRL = str_context.gic_dist_ctrl;
}

/*
 * Restore peripheral states
 */
static void str_restore_peripheral_context(void)
{
    for (int i = 0; i < MAX_PERIPHERAL_REGS; i++) {
        uint32_t base_addr = str_context.peripheral_ctx[i].base_addr;
        
        if (base_addr == 0) {
            break; // End of context data
        }
        
        if (base_addr == UART_BASE) {
            // Restore UART
            UART->BAUD = str_context.peripheral_ctx[i].reg_values[1];
            UART->FIFO_CTRL = str_context.peripheral_ctx[i].reg_values[2];
            UART->CTRL = str_context.peripheral_ctx[i].reg_values[0]; // Enable last
        }
        else if ((base_addr >= GPIO_BASE) && (base_addr < (GPIO_BASE + (NUM_GPIO_PORTS * GPIO_PORT_SIZE)))) {
            // Restore GPIO
            int port = (base_addr - GPIO_BASE) / GPIO_PORT_SIZE;
            GPIO[port]->PULLUP = str_context.peripheral_ctx[i].reg_values[2];
            GPIO[port]->PULLDOWN = str_context.peripheral_ctx[i].reg_values[3];
            GPIO[port]->DIR = str_context.peripheral_ctx[i].reg_values[0];
            GPIO[port]->DATA = str_context.peripheral_ctx[i].reg_values[1];
        }
        else if (base_addr == TIMER_BASE) {
            // Restore Timer
            TIMER->RELOAD = str_context.peripheral_ctx[i].reg_values[1];
            TIMER->CTRL = str_context.peripheral_ctx[i].reg_values[0];
        }
    }
}

/*
 * Main STR resume function - called from wakeup interrupt handler
 */
int str_resume_system(void)
{
    str_current_state = STR_STATE_RESUMING;
    
    // Restore CPU power mode
    PMU->CPU_POWER_CTRL = PMU_CPU_ACTIVE_MODE;
    
    // Restore DDR power
    PMU->DDR_POWER = PMU_DDR_NORMAL_MODE;
    
    // Exit DDR self-refresh mode
    DDR_CTRL->SELF_REFRESH = DDR_EXIT_SELF_REFRESH;
    while (DDR_CTRL->STATUS & DDR_SELF_REFRESH_ACTIVE);
    
    // Verify context integrity
    if (!str_verify_context_integrity()) {
        str_current_state = STR_STATE_RESUME_FAILED;
        return -1; // Context corrupted, need cold boot recovery
    }
    
    // Restore system context
    str_restore_cpu_context();
    str_restore_gic_context();
    str_restore_peripheral_context();
    
    // Clear wakeup interrupt sources
    RTC->INTERRUPT_CLEAR = RTC_ALARM_IRQ;
    GPIO[POWER_BUTTON_PORT]->IRQ_CLEAR = (1 << POWER_BUTTON_PIN);
    
    // Power up disabled domains
    PMU->POWER_DOMAIN_CTRL &= ~(PMU_POWER_DOWN_GPU | PMU_POWER_DOWN_VIDEO);
    
    str_current_state = STR_STATE_NORMAL;
    return 0; // Resume successful
}

/*
 * Get current STR state - useful for debugging
 */
str_state_t str_get_current_state(void)
{
    return str_current_state;
}

/*
 * Check if system resumed from STR
 */
bool str_is_resume_boot(void)
{
    uint32_t wakeup_status = PMU->WAKEUP_STATUS;
    return (wakeup_status & PMU_STR_WAKEUP_FLAG) != 0;
}
