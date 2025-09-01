/*
 * Hardware Register Definitions
 * Common definitions used across ARM boot code examples
 */

#ifndef HARDWARE_REGS_H
#define HARDWARE_REGS_H

#include <stdint.h>

/* Base addresses for major hardware components */
#define DDR_BASE                0x80000000
#define DDR_SIZE                (512 * 1024 * 1024)  /* 512MB */
#define SRAM_BASE              0x40000000
#define SRAM_SIZE              (256 * 1024)          /* 256KB */

/* Clock and Power Management */
#define CLK_BASE               0x44E00000
#define PMU_BASE               0x44E07000
#define PLL_BASE               (CLK_BASE + 0x500)

/* Memory Controller */
#define DDR_CTRL_BASE          0x4C000000
#define DDR_PHY_BASE           (DDR_CTRL_BASE + 0x2000)

/* Peripherals */
#define UART_BASE              0x44E09000
#define GPIO_BASE              0x44E07000
#define TIMER_BASE             0x44E05000
#define SPI_BASE               0x48030000
#define I2C_BASE               0x44E0B000
#define USB_BASE               0x47400000
#define ETH_BASE               0x4A100000
#define RTC_BASE               0x44E3E000

/* Interrupt Controller */
#define GIC_BASE               0x48240000
#define GIC_DIST_BASE          (GIC_BASE + 0x1000)
#define GIC_CPU_BASE           (GIC_BASE + 0x2000)

/* Memory Map for boot code */
#define SRAM_STACK_TOP         (SRAM_BASE + SRAM_SIZE - 0x1000)
#define SVC_STACK_TOP          (SRAM_STACK_TOP)
#define IRQ_STACK_TOP          (SVC_STACK_TOP - 0x1000)
#define FIQ_STACK_TOP          (IRQ_STACK_TOP - 0x400)
#define ABORT_STACK_TOP        (FIQ_STACK_TOP - 0x400)
#define UNDEF_STACK_TOP        (ABORT_STACK_TOP - 0x200)

#define PAGE_TABLE_BASE        0x80000000
#define VECTOR_BASE_ADDR       0x80001000

/*
 * Clock Management Registers
 */
typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t STATUS;
    volatile uint32_t RESERVED[2];
} osc_regs_t;

typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t STATUS;
    volatile uint32_t RESERVED[2];
} pll_regs_t;

typedef struct {
    volatile uint32_t SEL;
    volatile uint32_t RESERVED[3];
} clk_mux_regs_t;

typedef struct {
    volatile uint32_t CPU;
    volatile uint32_t AHB;
    volatile uint32_t APB;
    volatile uint32_t DDR;
} clk_div_regs_t;

typedef struct {
    volatile uint32_t UART_CLK;
    volatile uint32_t SPI;
    volatile uint32_t I2C;
    volatile uint32_t RESERVED;
} peri_clk_regs_t;

#define MAIN_OSC               ((osc_regs_t *)(CLK_BASE + 0x100))
#define PLL                    ((pll_regs_t *)(PLL_BASE))
#define CLK_MUX                ((clk_mux_regs_t *)(CLK_BASE + 0x200))
#define CLK_DIV                ((clk_div_regs_t *)(CLK_BASE + 0x300))
#define PERI_CLK               ((peri_clk_regs_t *)(CLK_BASE + 0x400))

/* Clock register bits */
#define OSC_ENABLE             (1 << 0)
#define OSC_24MHZ              (1 << 1)
#define OSC_READY              (1 << 0)

#define PLL_ENABLE             (1 << 0)
#define PLL_MUL(x)             (((x) & 0xFF) << 8)
#define PLL_DIV(x)             (((x) & 0xF) << 4)
#define PLL_LOCKED             (1 << 0)

#define CLK_SOURCE_OSC         0
#define CLK_SOURCE_PLL         1

/*
 * Power Management Unit
 */
typedef struct {
    volatile uint32_t CPU_POWER_CTRL;
    volatile uint32_t DDR_POWER;
    volatile uint32_t POWER_DOMAIN_CTRL;
    volatile uint32_t WAKEUP_ENABLE;
    volatile uint32_t WAKEUP_STATUS;
    volatile uint32_t DDR_VOLTAGE;
} pmu_regs_t;

#define PMU                    ((pmu_regs_t *)PMU_BASE)

/* PMU register bits */
#define PMU_CPU_ACTIVE_MODE    0x0
#define PMU_CPU_SUSPEND_MODE   0x1
#define PMU_POWER_ON           0x1
#define PMU_DDR_NORMAL_MODE    0x0
#define PMU_DDR_RETENTION_MODE 0x1
#define PMU_DDR_NORMAL_VOLTAGE 0x3
#define PMU_DDR_RETENTION_VOLTAGE 0x1

#define PMU_POWER_DOWN_GPU     (1 << 0)
#define PMU_POWER_DOWN_VIDEO   (1 << 1)

#define PMU_RTC_WAKEUP         (1 << 0)
#define PMU_GPIO_WAKEUP        (1 << 1)
#define PMU_USB_WAKEUP         (1 << 2)
#define PMU_ETH_WAKEUP         (1 << 3)
#define PMU_STR_WAKEUP_FLAG    (1 << 31)

/*
 * DDR Controller and PHY
 */
typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t STATUS;
    volatile uint32_t CONFIG;
    volatile uint32_t TIMING0;
    volatile uint32_t TIMING1;
    volatile uint32_t ENABLE;
    volatile uint32_t INIT;
    volatile uint32_t SELF_REFRESH;
} ddr_ctrl_regs_t;

typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t STATUS;
    volatile uint32_t RESET;
    volatile uint32_t IMPEDANCE;
    volatile uint32_t DRIVE_STRENGTH;
    volatile uint32_t SLEW_RATE;
    volatile uint32_t TRAIN_CTRL;
    volatile uint32_t TRAIN_STATUS;
} ddr_phy_regs_t;

#define DDR_CTRL               ((ddr_ctrl_regs_t *)DDR_CTRL_BASE)
#define DDR_PHY                ((ddr_phy_regs_t *)DDR_PHY_BASE)

/* DDR register bits */
#define DDR_SIZE_512MB         (1 << 0)
#define DDR_WIDTH_32BIT        (1 << 4)
#define DDR_TYPE_DDR3          (2 << 8)
#define DDR_BANKS_8            (3 << 12)
#define DDR_BURST_8            (3 << 16)

#define DDR_READY              (1 << 0)
#define DDR_CTRL_INIT_COMPLETE (1 << 1)
#define DDR_SELF_REFRESH_ACTIVE (1 << 2)

#define DDR_CTRL_INIT_START    (1 << 0)
#define DDR_ENTER_SELF_REFRESH (1 << 0)
#define DDR_EXIT_SELF_REFRESH  (0 << 0)

#define DDR_PHY_RESET_ASSERT   (1 << 0)
#define DDR_PHY_RESET_DEASSERT (0 << 0)
#define DDR_PHY_IMP_40_OHM     (1 << 0)
#define DDR_PHY_DRIVE_NORMAL   (1 << 0)
#define DDR_PHY_SLEW_FAST      (1 << 0)

#define DDR_PHY_TRAIN_START    (1 << 0)
#define DDR_PHY_TRAIN_COMPLETE (1 << 0)
#define DDR_PHY_TRAIN_ERROR    (1 << 1)

/*
 * UART Registers
 */
typedef struct {
    volatile uint32_t DATA;
    volatile uint32_t STATUS;
    volatile uint32_t CTRL;
    volatile uint32_t BAUD;
    volatile uint32_t FIFO_CTRL;
} uart_regs_t;

#define UART                   ((uart_regs_t *)UART_BASE)

/* UART register bits */
#define UART_ENABLE            (1 << 0)
#define UART_TX_ENABLE         (1 << 1)
#define UART_RX_ENABLE         (1 << 2)
#define UART_TX_READY          (1 << 0)
#define UART_RX_READY          (1 << 1)
#define UART_BAUD_115200       115200

/*
 * GPIO Registers
 */
#define NUM_GPIO_PORTS         4
#define GPIO_PORT_SIZE         0x1000

typedef struct {
    volatile uint32_t DATA;
    volatile uint32_t DIR;
    volatile uint32_t PULLUP;
    volatile uint32_t PULLDOWN;
    volatile uint32_t IRQ_ENABLE;
    volatile uint32_t IRQ_TYPE;
    volatile uint32_t IRQ_CLEAR;
    volatile uint32_t WAKEUP_ENABLE;
    volatile uint32_t POWER_CTRL;
} gpio_regs_t;

#define GPIO                   ((gpio_regs_t (*)[NUM_GPIO_PORTS])(GPIO_BASE))

/* GPIO register bits */
#define GPIO_IRQ_FALLING_EDGE  (1 << 0)
#define GPIO_IRQ_RISING_EDGE   (1 << 1)
#define GPIO_POWER_NORMAL      (1 << 0)
#define GPIO_POWER_DOWN        (0 << 0)

/* Common GPIO pin definitions */
#define POWER_BUTTON_PORT      0
#define POWER_BUTTON_PIN       3
#define GPIO_DATA_OFFSET       0x0

/*
 * Interrupt Controller (GIC)
 */
typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t TYPE;
    volatile uint32_t IIDR;
    volatile uint32_t RESERVED0;
    volatile uint32_t ENABLE_SET[32];
    volatile uint32_t ENABLE_CLEAR[32];
    volatile uint32_t PENDING_SET[32];
    volatile uint32_t PENDING_CLEAR[32];
    volatile uint32_t PRIORITY[256];
} gic_dist_regs_t;

typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t PRIORITY_MASK;
    volatile uint32_t BINARY_POINT;
    volatile uint32_t IAR;
    volatile uint32_t EOIR;
} gic_cpu_regs_t;

#define GIC_DIST               ((gic_dist_regs_t *)GIC_DIST_BASE)
#define GIC_CPU                ((gic_cpu_regs_t *)GIC_CPU_BASE)
#define GIC                    ((gic_dist_regs_t *)GIC_DIST_BASE) /* Legacy compatibility */

/* GIC register bits */
#define GIC_ENABLE             (1 << 0)

/* IRQ definitions */
#define RTC_IRQ                27
#define GPIO_WAKEUP_IRQ        28
#define USB_WAKEUP_IRQ         29
#define TIMER_IRQ              30

/* GIC register offsets (for assembly code) */
#define GIC_IAR_OFFSET         0x0C
#define GIC_EOIR_OFFSET        0x10

/*
 * Timer Registers
 */
typedef struct {
    volatile uint32_t CURRENT;
    volatile uint32_t RELOAD;
    volatile uint32_t CTRL;
    volatile uint32_t STATUS;
} timer_regs_t;

#define TIMER                  ((timer_regs_t *)TIMER_BASE)

/* Timer register bits */
#define TIMER_ENABLE           (1 << 0)
#define TIMER_INTERRUPT_ENABLE (1 << 1)
#define TIMER_1MS_TICKS        (800000)  /* Assuming 800MHz CPU clock */

/*
 * RTC Registers
 */
typedef struct {
    volatile uint32_t CURRENT_TIME;
    volatile uint32_t ALARM_TIME;
    volatile uint32_t CTRL;
    volatile uint32_t INTERRUPT_ENABLE;
    volatile uint32_t INTERRUPT_CLEAR;
} rtc_regs_t;

#define RTC                    ((rtc_regs_t *)RTC_BASE)

/* RTC register bits */
#define RTC_ALARM_ENABLE       (1 << 0)
#define RTC_ALARM_IRQ_ENABLE   (1 << 1)
#define RTC_WAKEUP_ENABLE      (1 << 2)
#define RTC_ALARM_IRQ          (1 << 0)

/*
 * USB Registers (simplified)
 */
typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t STATUS;
    volatile uint32_t POWER_CTRL;
} usb_regs_t;

#define USB                    ((usb_regs_t *)USB_BASE)

/* USB register bits */
#define USB_REMOTE_WAKEUP_ENABLE (1 << 3)

/*
 * Ethernet Registers (simplified)
 */
typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t STATUS;
    volatile uint32_t WAKEUP_CTRL;
} eth_regs_t;

#define ETH                    ((eth_regs_t *)ETH_BASE)

/* Ethernet register bits */
#define ETH_MAGIC_PACKET_WAKEUP (1 << 0)

/*
 * ARM System Control Register bits
 */
#define SCTLR_M                (1 << 0)   /* MMU Enable */
#define SCTLR_A                (1 << 1)   /* Alignment check */
#define SCTLR_C                (1 << 2)   /* D-cache Enable */
#define SCTLR_W                (1 << 3)   /* Write buffer */
#define SCTLR_P                (1 << 4)   /* 32-bit exception handlers */
#define SCTLR_D                (1 << 5)   /* 26-bit address space */
#define SCTLR_L                (1 << 6)   /* Late abort model */
#define SCTLR_B                (1 << 7)   /* Big endian */
#define SCTLR_S                (1 << 8)   /* System protection */
#define SCTLR_R                (1 << 9)   /* ROM protection */
#define SCTLR_F                (1 << 10)  /* Implementation defined */
#define SCTLR_Z                (1 << 11)  /* Branch prediction */
#define SCTLR_I                (1 << 12)  /* I-cache Enable */
#define SCTLR_V                (1 << 13)  /* High exception vectors */
#define SCTLR_RR               (1 << 14)  /* Round robin replacement */
#define SCTLR_L4               (1 << 15)  /* Ignore ARMv4 load/store */

/*
 * Function prototypes for hardware initialization
 */
extern int boot_main(void);
extern void boot_error_handler(int error_code);
extern void setup_page_tables(void);
extern void load_next_stage(void);

/* Cache operations */
static inline void invalidate_icache_all(void)
{
    __asm__ volatile ("mcr p15, 0, %0, c7, c5, 0" : : "r" (0));
}

static inline void invalidate_dcache_all(void)
{
    __asm__ volatile ("mcr p15, 0, %0, c7, c6, 0" : : "r" (0));
}

static inline void flush_dcache_all(void)
{
    __asm__ volatile ("mcr p15, 0, %0, c7, c10, 0" : : "r" (0));
}

static inline void enable_interrupts(void)
{
    __asm__ volatile (
        "mrs r0, cpsr\n"
        "bic r0, r0, #0xC0\n"  /* Clear I and F bits */
        "msr cpsr, r0\n"
        : : : "r0"
    );
}

static inline void disable_interrupts(void)
{
    __asm__ volatile (
        "mrs r0, cpsr\n"
        "orr r0, r0, #0xC0\n"  /* Set I and F bits */
        "msr cpsr, r0\n"
        : : : "r0"
    );
}

/* Simple delay function */
static inline void udelay(uint32_t us)
{
    volatile uint32_t count = us * 800; /* Assuming 800MHz CPU */
    while (count--);
}

#endif /* HARDWARE_REGS_H */
