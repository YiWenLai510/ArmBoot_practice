/*
 * ARM Boot Code - Assembly Startup
 * This file contains the initial assembly code that runs before C code
 */

.section .vectors, "ax"
.align 2

/*
 * Exception Vector Table
 * This is the first code that executes after reset
 */
.global vector_table
vector_table:
    b       reset_handler       /* Reset */
    b       undefined_handler   /* Undefined instruction */
    b       svc_handler        /* Software interrupt (SVC) */
    b       prefetch_handler   /* Prefetch abort */
    b       data_handler       /* Data abort */
    nop                        /* Reserved */
    b       irq_handler        /* IRQ */
    b       fiq_handler        /* FIQ */

.section .text
.align 2

/*
 * Reset Handler - Entry point after system reset
 */
.global reset_handler
.type reset_handler, %function
reset_handler:
    /* Disable interrupts immediately */
    mrs     r0, cpsr
    orr     r0, r0, #0xC0       /* Disable FIQ (bit 6) and IRQ (bit 7) */
    msr     cpsr, r0

    /* Set processor to Supervisor mode */
    bic     r0, r0, #0x1F       /* Clear mode bits [4:0] */
    orr     r0, r0, #0x13       /* Set Supervisor mode (10011) */
    msr     cpsr, r0

    /*
     * Set up stacks for different processor modes
     * This is critical for proper exception handling
     */
    
    /* Set up Supervisor mode stack (main stack) */
    ldr     sp, =svc_stack_top
    
    /* Set up IRQ mode stack */
    msr     cpsr, #0xD2         /* IRQ mode, IRQ and FIQ disabled */
    ldr     sp, =irq_stack_top
    
    /* Set up FIQ mode stack */
    msr     cpsr, #0xD1         /* FIQ mode, IRQ and FIQ disabled */
    ldr     sp, =fiq_stack_top
    
    /* Set up Abort mode stack */
    msr     cpsr, #0xD7         /* Abort mode, IRQ and FIQ disabled */
    ldr     sp, =abort_stack_top
    
    /* Set up Undefined mode stack */
    msr     cpsr, #0xDB         /* Undefined mode, IRQ and FIQ disabled */
    ldr     sp, =undef_stack_top
    
    /* Return to Supervisor mode */
    msr     cpsr, #0xD3         /* Supervisor mode, IRQ and FIQ disabled */
    ldr     sp, =svc_stack_top

    /*
     * Disable MMU and caches initially
     * We'll enable them later in C code after proper setup
     */
    mrc     p15, 0, r0, c1, c0, 0   /* Read SCTLR */
    bic     r0, r0, #0x1            /* Disable MMU */
    bic     r0, r0, #0x4            /* Disable D-cache */
    bic     r0, r0, #0x1000         /* Disable I-cache */
    mcr     p15, 0, r0, c1, c0, 0   /* Write SCTLR */

    /* Invalidate all caches and TLB */
    mov     r0, #0
    mcr     p15, 0, r0, c7, c5, 0   /* Invalidate I-cache */
    mcr     p15, 0, r0, c7, c6, 0   /* Invalidate D-cache */
    mcr     p15, 0, r0, c8, c7, 0   /* Invalidate TLB */

    /* Data synchronization barrier */
    dsb
    isb

    /*
     * Set up exception vector base address
     * Point to our vector table
     */
    ldr     r0, =vector_table
    mcr     p15, 0, r0, c12, c0, 0  /* Write VBAR */

    /*
     * Enable VFP/NEON if present
     * Check if VFP is available first
     */
    mrc     p15, 0, r0, c1, c0, 2   /* Read CPACR */
    orr     r0, r0, #(0xF << 20)    /* Enable full access to CP10 & CP11 */
    mcr     p15, 0, r0, c1, c0, 2   /* Write CPACR */
    isb                              /* Instruction barrier */
    
    /* Enable VFP - only if VFP is present */
    mov     r0, #0x40000000         /* Set EN bit in FPEXC */
    .word   0xeee80a10              /* vmsr fpexc, r0 - encoded instruction */

    /*
     * Jump to C code main function
     * This is where the real boot logic happens
     */
    bl      boot_main

    /* Should never return, but just in case... */
    b       .

/*
 * Exception Handlers
 * Simple handlers for interview demonstration
 */

undefined_handler:
    /* Save context */
    stmfd   sp!, {r0-r12, lr}
    
    /* Simple error indication */
    ldr     r0, =0x12345678         /* Error pattern */
    ldr     r1, =GPIO_BASE
    str     r0, [r1, #GPIO_DATA_OFFSET]
    
    /* Halt */
    b       .

svc_handler:
    /* Software interrupt handler */
    stmfd   sp!, {r0-r12, lr}
    
    /* Add SVC handling logic here */
    
    ldmfd   sp!, {r0-r12, pc}^      /* Return from exception */

prefetch_handler:
    /* Prefetch abort handler */
    sub     lr, lr, #4              /* Adjust return address */
    stmfd   sp!, {r0-r12, lr}
    
    /* Handle prefetch abort */
    
    ldmfd   sp!, {r0-r12, pc}^

data_handler:
    /* Data abort handler */
    sub     lr, lr, #8              /* Adjust return address */
    stmfd   sp!, {r0-r12, lr}
    
    /* Handle data abort */
    
    ldmfd   sp!, {r0-r12, pc}^

irq_handler:
    /* IRQ handler */
    sub     lr, lr, #4              /* Adjust return address */
    stmfd   sp!, {r0-r12, lr}
    
    /* Read interrupt source and handle */
    ldr     r0, =GIC_BASE
    ldr     r1, [r0, #GIC_IAR_OFFSET]   /* Read interrupt acknowledge */
    
    /* Add interrupt handling logic here */
    
    /* Write end of interrupt */
    str     r1, [r0, #GIC_EOIR_OFFSET]
    
    ldmfd   sp!, {r0-r12, pc}^

fiq_handler:
    /* FIQ handler - fast interrupt */
    sub     lr, lr, #4              /* Adjust return address */
    
    /* FIQ has dedicated registers r8-r14_fiq */
    /* Handle fast interrupt here */
    
    subs    pc, lr, #0              /* Return from FIQ */

/*
 * Memory layout and constants
 */
.section .data

/* Stack definitions - located in on-chip SRAM for early boot */
.align 3
    .space  0x1000
svc_stack_top:

    .space  0x400
irq_stack_top:

    .space  0x400
fiq_stack_top:

    .space  0x200
abort_stack_top:

    .space  0x200
undef_stack_top:

/*
 * Hardware register addresses
 * These would normally be defined in a header file
 */
.equ GPIO_BASE,         0x40020000
.equ GPIO_DATA_OFFSET,  0x00

.equ GIC_BASE,          0x40040000
.equ GIC_IAR_OFFSET,    0x0C
.equ GIC_EOIR_OFFSET,   0x10

/*
 * Page table setup for MMU (simplified example)
 */
.section .bss
.align 14                           /* 16KB alignment for page table */
.global page_table_l1
page_table_l1:
    .space 0x4000                   /* 16KB for L1 page table */

.end
