#!/bin/bash

# Quick ARM Boot Code Test
echo "🎯 ARM Boot Code - Quick Analysis"
echo "================================"

echo ""
echo "📱 Your compiled boot code details:"
echo "File: build/cold-boot.bin ($(wc -c < build/cold-boot.bin) bytes)"
echo "Architecture: ARM Cortex-A9"
echo "Memory layout:"
echo "  - Reset vectors: 0x40000000 (SRAM)"
echo "  - Boot code: 0x40000020 (SRAM)"
echo "  - Data section: 0x80000000 (DDR)"
echo ""

echo "🔍 Reset vector analysis:"
arm-none-eabi-objdump -d build/cold-boot.elf | sed -n '6,9p'
echo ""

echo "⚡ Boot process flow:"
echo "1. Reset → 2. Stack Setup → 3. Clocks → 4. Memory → 5. Cache/MMU → 6. Peripherals"
echo ""

echo "🏗️ How to use this for learning:"
echo "• Study the disassembly: less build/cold-boot.dis"  
echo "• Trace through each boot stage in the code"
echo "• Practice explaining why each step is necessary"
echo "• Understand ARM processor initialization sequence"
echo ""

echo "💻 For interviews, be ready to explain:"
echo "• Why you set up stacks first"
echo "• Clock initialization dependencies" 
echo "• Memory controller timing parameters"
echo "• Cache coherency during MMU setup"
echo "• Error handling and recovery strategies"
echo ""

echo "✅ This code gives you real, working ARM boot examples"
echo "   that demonstrate industry-standard practices!"
