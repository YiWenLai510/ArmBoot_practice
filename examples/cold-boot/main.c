/*
 * ARM Boot Code Example - Cold Boot Implementation
 * This is a simplified example showing key concepts for interview preparation
 */

#include <stdint.h>
#include <stdbool.h>
#include "hardware_regs.h"

// Boot stages - useful for debugging and progress tracking
typedef enum {
    BOOT_STAGE_START = 0,
    BOOT_STAGE_CLOCKS,
    BOOT_STAGE_MEMORY,
    BOOT_STAGE_CACHE_MMU,
    BOOT_STAGE_PERIPHERALS,
    BOOT_STAGE_COMPLETE
} boot_stage_t;

static volatile boot_stage_t current_boot_stage = BOOT_STAGE_START;

// Boot configuration structure
typedef struct {
    uint32_t cpu_freq_mhz;
    uint32_t ddr_size_mb;
    uint32_t ddr_freq_mhz;
    bool enable_caches;
    bool enable_mmu;
} boot_config_t;

static const boot_config_t boot_config = {
    .cpu_freq_mhz = 800,
    .ddr_size_mb = 512,
    .ddr_freq_mhz = 400,
    .enable_caches = true,
    .enable_mmu = true
};

/*
 * Stage 1: Clock System Initialization
 * Critical for all subsequent operations
 */
static int init_clock_system(void)
{
    current_boot_stage = BOOT_STAGE_CLOCKS;
    
    // Enable main crystal oscillator (24MHz)
    MAIN_OSC->CTRL = OSC_ENABLE | OSC_24MHZ;
    
    // Wait for oscillator to stabilize (typical 1-5ms)
    uint32_t timeout = 10000;
    while (!(MAIN_OSC->STATUS & OSC_READY) && --timeout) {
        // Small delay loop
        for (volatile int i = 0; i < 100; i++);
    }
    
    if (timeout == 0) {
        return -1; // Oscillator failed to start
    }
    
    // Configure main PLL for desired CPU frequency
    // Formula: Output = Input * MULT / DIV
    // 24MHz * 100 / 3 = 800MHz
    PLL->CTRL = PLL_ENABLE | PLL_MUL(100) | PLL_DIV(3);
    
    // Wait for PLL to lock
    timeout = 50000;
    while (!(PLL->STATUS & PLL_LOCKED) && --timeout) {
        for (volatile int i = 0; i < 10; i++);
    }
    
    if (timeout == 0) {
        return -2; // PLL failed to lock
    }
    
    // Configure clock dividers for peripherals
    CLK_DIV->CPU = 1;      // CPU runs at full PLL speed
    CLK_DIV->AHB = 2;      // AHB bus at 400MHz
    CLK_DIV->APB = 4;      // APB bus at 200MHz
    CLK_DIV->DDR = 2;      // DDR at 400MHz
    
    // Switch system clock to PLL
    CLK_MUX->SEL = CLK_SOURCE_PLL;
    
    // Configure peripheral clocks
    PERI_CLK->UART_CLK = CLK_DIV->APB;  // UART clock
    PERI_CLK->SPI = CLK_DIV->APB;   // SPI clock
    PERI_CLK->I2C = CLK_DIV->APB;   // I2C clock
    
    return 0;
}

/*
 * Stage 2: Memory Controller Initialization
 * Most complex and critical part of boot process
 */
static int init_memory_controller(void)
{
    current_boot_stage = BOOT_STAGE_MEMORY;
    
    // Power up DDR power domain
    PMU->DDR_POWER = PMU_POWER_ON;
    
    // Wait for power stabilization
    for (volatile int i = 0; i < 10000; i++);
    
    // Reset DDR PHY
    DDR_PHY->RESET = DDR_PHY_RESET_ASSERT;
    for (volatile int i = 0; i < 1000; i++);
    DDR_PHY->RESET = DDR_PHY_RESET_DEASSERT;
    
    // Configure DDR PHY for DDR3-800 (400MHz)
    DDR_PHY->IMPEDANCE = DDR_PHY_IMP_40_OHM;
    DDR_PHY->DRIVE_STRENGTH = DDR_PHY_DRIVE_NORMAL;
    DDR_PHY->SLEW_RATE = DDR_PHY_SLEW_FAST;
    
    // Configure DDR controller timing (DDR3-800 example)
    DDR_CTRL->TIMING0 = (37 << 24) |  // tRAS (37 cycles @ 400MHz)
                        (13 << 16) |  // tRCD (13 cycles)
                        (13 << 8) |   // tRP (13 cycles)
                        (4 << 0);     // tCL (CAS latency)
    
    DDR_CTRL->TIMING1 = (6 << 24) |   // tWR (6 cycles)
                        (52 << 16) |  // tRFC (52 cycles)
                        (4 << 8) |    // tRRD (4 cycles)
                        (4 << 0);     // tWTR (4 cycles)
    
    // Configure memory organization
    DDR_CTRL->CONFIG = DDR_SIZE_512MB | 
                       DDR_WIDTH_32BIT | 
                       DDR_TYPE_DDR3 |
                       DDR_BANKS_8 |
                       DDR_BURST_8;
    
    // Start DDR PHY training
    DDR_PHY->TRAIN_CTRL = DDR_PHY_TRAIN_START;
    
    uint32_t timeout = 100000;
    while (!(DDR_PHY->TRAIN_STATUS & DDR_PHY_TRAIN_COMPLETE) && --timeout) {
        for (volatile int i = 0; i < 100; i++);
    }
    
    if (timeout == 0) {
        return -1; // PHY training failed
    }
    
    // Check training results
    if (DDR_PHY->TRAIN_STATUS & DDR_PHY_TRAIN_ERROR) {
        return -2; // Training completed with errors
    }
    
    // Initialize DDR controller
    DDR_CTRL->INIT = DDR_CTRL_INIT_START;
    
    timeout = 50000;
    while (!(DDR_CTRL->STATUS & DDR_CTRL_INIT_COMPLETE) && --timeout) {
        for (volatile int i = 0; i < 100; i++);
    }
    
    if (timeout == 0) {
        return -3; // DDR initialization failed
    }
    
    // Enable DDR controller
    DDR_CTRL->ENABLE = 1;
    
    // Basic memory test
    volatile uint32_t *test_addr = (uint32_t *)DDR_BASE;
    *test_addr = 0x12345678;
    if (*test_addr != 0x12345678) {
        return -4; // Basic memory test failed
    }
    
    return 0;
}

/*
 * Stage 3: Cache and MMU Setup
 * Enables high-performance memory access
 */
static int init_cache_mmu(void)
{
    current_boot_stage = BOOT_STAGE_CACHE_MMU;
    
    if (!boot_config.enable_caches && !boot_config.enable_mmu) {
        return 0; // Skip if disabled
    }
    
    // Invalidate all caches before enabling
    __asm__ volatile (
        "mov r0, #0\n"
        "mcr p15, 0, r0, c7, c5, 0\n"  // Invalidate I-cache
        "mcr p15, 0, r0, c7, c6, 0\n"  // Invalidate D-cache
        : : : "r0"
    );
    
    if (boot_config.enable_mmu) {
        // Set up basic page tables (simplified)
        extern void setup_page_tables(void);
        setup_page_tables();
        
        // Set translation table base register
        __asm__ volatile (
            "mcr p15, 0, %0, c2, c0, 0\n"  // TTBR0
            : : "r" (PAGE_TABLE_BASE)
        );
        
        // Set domain access control
        uint32_t dacr = 0x55555555; // Client access for all domains
        __asm__ volatile (
            "mcr p15, 0, %0, c3, c0, 0\n"  // DACR
            : : "r" (dacr)
        );
    }
    
    // Enable MMU and caches
    uint32_t sctlr;
    __asm__ volatile ("mrc p15, 0, %0, c1, c0, 0" : "=r" (sctlr));
    
    if (boot_config.enable_mmu) {
        sctlr |= (1 << 0);  // Enable MMU
    }
    if (boot_config.enable_caches) {
        sctlr |= (1 << 2);  // Enable D-cache
        sctlr |= (1 << 12); // Enable I-cache
    }
    
    __asm__ volatile ("mcr p15, 0, %0, c1, c0, 0" : : "r" (sctlr));
    
    // Memory barriers to ensure everything is in sync
    __asm__ volatile (
        "dsb\n"
        "isb\n"
    );
    
    return 0;
}

/*
 * Stage 4: Essential Peripheral Initialization
 */
static int init_peripherals(void)
{
    current_boot_stage = BOOT_STAGE_PERIPHERALS;
    
    // Initialize UART for debug output
    UART->BAUD = UART_BAUD_115200;
    UART->CTRL = UART_ENABLE | UART_TX_ENABLE | UART_RX_ENABLE;
    
    // Initialize GPIO
    (*GPIO)[0].DIR = 0; // All inputs by default
    (*GPIO)[0].PULLUP = 0xFFFFFFFF; // Enable pull-ups
    
    // Initialize interrupt controller
    GIC->CTRL = GIC_ENABLE;
    
    // Clear all pending interrupts
    for (int i = 0; i < 32; i++) {
        GIC->PENDING_CLEAR[i] = 0xFFFFFFFF;
    }
    
    // Set interrupt priorities (higher number = lower priority)
    for (int i = 0; i < 256; i++) {
        GIC->PRIORITY[i] = 0x80; // Medium priority
    }
    
    // Initialize system timer
    TIMER->RELOAD = TIMER_1MS_TICKS;
    TIMER->CTRL = TIMER_ENABLE | TIMER_INTERRUPT_ENABLE;
    
    return 0;
}

/*
 * C runtime initialization
 */
static void init_c_runtime(void)
{
    extern uint32_t __bss_start[], __bss_end[];
    extern uint32_t __data_start[], __data_end[], __data_load_start[];
    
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

/*
 * Simple debug output function
 */
static void debug_print(const char *msg)
{
    while (*msg) {
        while (!(UART->STATUS & UART_TX_READY));
        UART->DATA = *msg++;
    }
}

/*
 * Set up basic page tables for MMU (simplified for demonstration)
 */
void setup_page_tables(void)
{
    // This is a simplified implementation for demonstration
    // Real implementation would be much more complex
    uint32_t *page_table = (uint32_t *)PAGE_TABLE_BASE;
    
    // Clear page table
    for (int i = 0; i < 4096; i++) {
        page_table[i] = 0;
    }
    
    // Map first 1GB as sections (1MB each)
    // This is a flat mapping: virtual address = physical address
    for (int i = 0; i < 1024; i++) {
        uint32_t addr = i << 20; // Section address
        page_table[i] = addr | 0x412; // Section, cacheable, bufferable
    }
}

/*
 * Load next stage bootloader or OS
 */
void load_next_stage(void)
{
    debug_print("ARM Boot: Loading next stage...\r\n");
    
    // In a real implementation, this would:
    // 1. Load bootloader from flash/SD/network
    // 2. Verify signature/checksum
    // 3. Set up execution environment
    // 4. Jump to loaded code
    
    // For demonstration, just indicate completion
    debug_print("ARM Boot: Next stage load completed (demo)\r\n");
    
    // In real code, we would jump to the loaded address:
    // void (*next_stage)(void) = (void *)BOOTLOADER_ADDRESS;
    // next_stage();
}

/*
 * Main boot function - called from assembly startup code
 */
int boot_main(void)
{
    int result;
    
    // Initialize C runtime environment
    init_c_runtime();
    
    // Stage 1: Clock system
    result = init_clock_system();
    if (result != 0) {
        // Can't use UART yet, use GPIO for error indication
        (*GPIO)[0].DATA = (1 << 0); // Error LED
        while (1); // Halt
    }
    
    // Stage 2: Memory controller
    result = init_memory_controller();
    if (result != 0) {
        (*GPIO)[0].DATA = (1 << 1); // Different error pattern
        while (1);
    }
    
    // Stage 3: Cache and MMU
    result = init_cache_mmu();
    if (result != 0) {
        (*GPIO)[0].DATA = (1 << 2);
        while (1);
    }
    
    // Stage 4: Peripherals
    result = init_peripherals();
    if (result != 0) {
        (*GPIO)[0].DATA = (1 << 3);
        while (1);
    }
    
    current_boot_stage = BOOT_STAGE_COMPLETE;
    
    // Boot completed successfully
    debug_print("ARM Boot: Cold boot completed successfully\r\n");
    
    // Hand off to next stage (bootloader, OS, etc.)
    extern void load_next_stage(void);
    load_next_stage();
    
    // Should never reach here
    debug_print("ARM Boot: ERROR - Returned from next stage\r\n");
    while (1);
}

/*
 * Error handler for boot failures
 * Provides diagnostic information
 */
void boot_error_handler(int error_code)
{
    // Use GPIO to indicate error stage
    (*GPIO)[0].DATA = current_boot_stage | (error_code << 4);
    
    // If UART is available, print error info
    if (current_boot_stage >= BOOT_STAGE_PERIPHERALS) {
        debug_print("ARM Boot: Fatal error in stage ");
        // Simple number to string conversion
        char stage_char = '0' + current_boot_stage;
        debug_print(&stage_char);
        debug_print(", error code ");
        char error_char = '0' + (error_code < 0 ? -error_code : error_code);
        debug_print(&error_char);
        debug_print("\r\n");
    }
    
    // Halt system in error state
    while (1) {
        // Toggle error LED for visibility
        (*GPIO)[0].DATA ^= (1 << 0);
        for (volatile int i = 0; i < 1000000; i++);
    }
}
