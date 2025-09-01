#!/bin/bash

# ARM Cold Boot Code Utilization Script
# This script demonstrates various ways to analyze and use the compiled boot code

echo "🚀 ARM Cold Boot Code Utilization Demo"
echo "======================================"

# Check if we're in the right directory
if [ ! -f "build/cold-boot.elf" ]; then
    echo "❌ Error: build/cold-boot.elf not found. Please run 'make cold-boot' first."
    exit 1
fi

echo ""
echo "📊 1. Analyzing Code Size and Memory Usage"
echo "----------------------------------------"
echo "Binary size: $(wc -c < build/cold-boot.bin) bytes"
echo ""
echo "Section breakdown:"
arm-none-eabi-size build/cold-boot.elf
echo ""

echo "📋 2. Examining the Memory Layout"
echo "--------------------------------"
arm-none-eabi-readelf -S build/cold-boot.elf | grep -E "(PROGBITS|NOBITS)"
echo ""

echo "🔍 3. Key Functions and Entry Points"
echo "-----------------------------------"
echo "Reset vector and main functions:"
arm-none-eabi-objdump -t build/cold-boot.elf | grep -E "(reset_handler|boot_main|init_)"
echo ""

echo "💾 4. Assembly Code Analysis"
echo "---------------------------"
echo "Reset vector (first instructions executed):"
arm-none-eabi-objdump -d build/cold-boot.elf | head -20
echo ""

echo "🧩 5. Boot Stages Identification"
echo "-------------------------------"
echo "Looking for boot stage functions:"
grep -n "BOOT_STAGE" cold-boot/main.c | head -5
echo ""

echo "⚡ 6. Performance Analysis"
echo "------------------------"
echo "Instruction count estimate:"
arm-none-eabi-objdump -d build/cold-boot.elf | grep -c "^[0-9a-f]\{8\}:"
echo ""

echo "🎯 7. Interview-Relevant Code Sections"
echo "-------------------------------------"
echo "Key areas to discuss in interviews:"
echo "  - Reset vector handling: Line $(grep -n "vector_table:" cold-boot/startup.S | cut -d: -f1)"
echo "  - Stack setup: Line $(grep -n "Set up stacks" cold-boot/startup.S | cut -d: -f1)"
echo "  - Clock initialization: Line $(grep -n "init_clock_system" cold-boot/main.c | head -1 | cut -d: -f1)"
echo "  - Memory controller: Line $(grep -n "init_memory_controller" cold-boot/main.c | head -1 | cut -d: -f1)"
echo "  - Cache/MMU setup: Line $(grep -n "init_cache_mmu" cold-boot/main.c | head -1 | cut -d: -f1)"
echo ""

echo "🔧 8. Practical Learning Exercises"
echo "==================================" 

cat << 'EOF'

Here are hands-on ways to use this cold boot code:

A. CODE ANALYSIS EXERCISES:
   1. Study the disassembly: less build/cold-boot.dis
   2. Trace execution flow from reset vector
   3. Identify ARM instruction patterns
   4. Understand function calling conventions

B. MODIFICATION EXERCISES:
   1. Change boot order in main.c and observe effects
   2. Add timing measurements between stages  
   3. Implement additional error handling
   4. Add new peripheral initialization

C. SIMULATION OPTIONS:
   1. QEMU Emulation:
      brew install qemu
      qemu-system-arm -M vexpress-a9 -cpu cortex-a9 \
          -kernel build/cold-boot.bin -nographic -serial stdio

   2. Hardware Debugging with GDB:
      qemu-system-arm -M vexpress-a9 -cpu cortex-a9 \
          -kernel build/cold-boot.bin -nographic -serial stdio -s -S &
      arm-none-eabi-gdb build/cold-boot.elf
      (gdb) target remote localhost:1234
      (gdb) b reset_handler
      (gdb) c

D. INTERVIEW PREPARATION:
   1. Explain each boot stage clearly
   2. Discuss why order matters
   3. Handle "what if" failure scenarios
   4. Show understanding of ARM architecture

E. REAL-WORLD ADAPTATIONS:
   1. Port to different ARM cores (Cortex-M, A-series)
   2. Adapt memory map for specific hardware
   3. Add device tree parsing
   4. Implement secure boot features

F. DEBUGGING TECHNIQUES:
   1. Use GPIO pins as debug indicators
   2. Add UART debug output at each stage
   3. Implement watchdog integration
   4. Create comprehensive error reporting

EOF

echo ""
echo "🎓 9. Next Steps for Learning"
echo "============================="
echo "1. Read through the generated disassembly in build/cold-boot.dis"
echo "2. Modify the code and rebuild to see changes"
echo "3. Study the linker script (boot.lds) to understand memory layout"
echo "4. Practice explaining the boot process step-by-step"
echo "5. Try the QEMU simulation to see the code 'run'"
echo ""

echo "✅ Demo completed! Your ARM boot code is ready for analysis and learning."
echo ""

# Optionally run QEMU if available
if command -v qemu-system-arm >/dev/null 2>&1; then
    echo "🔥 Bonus: QEMU is available! Try running:"
    echo "   qemu-system-arm -M vexpress-a9 -cpu cortex-a9 -kernel build/cold-boot.bin -nographic -serial stdio"
    echo ""
fi
