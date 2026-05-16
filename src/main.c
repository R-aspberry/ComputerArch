#include <stdio.h>
#include <stdint.h>
#include "hardware/memory.h"
#include "hardware/registerFile.h"
#include "logic/pipeline.h"
#include "logic/alu.h"

// Define OP_HALT just for this test file if it isn't in pipeline.h yet
#ifndef OP_HALT
#define OP_HALT 0xF 
#endif

// Prototype so main knows excuteMemory exists
void excuteMemory(void);

// Helper function to build a 16-bit instruction
uint16_t build_instruction(uint8_t opcode, uint8_t r1, uint8_t imm_r2) {
    return (opcode << 12) | ((r1 & 0x3F) << 6) | (imm_r2 & 0x3F);
}

int main() {
    printf("Starting CPU Pipeline Simulation...\n");

    // 1. Initialize Hardware
    init_memory();
    init_register_file();

    // 2. Load a test program into memory
    // Program:
    // 1. MOVI R1, 10   (Load 10 into R1)
    // 2. MOVI R2, 15   (Load 15 into R2)
    // 3. ADD  R1, R2   (R1 = R1 + R2 -> R1 should become 25)
    // 4. STR  R1, 0    (Store R1's value into memory address 0)
    // 5. HALT          (Stop execution)
    
    write_instruction(0, build_instruction(OP_MOVI, 1, 10));
    write_instruction(1, build_instruction(OP_MOVI, 2, 15));
    write_instruction(2, build_instruction(OP_ADD, 1, 2));
    write_instruction(3, build_instruction(OP_STR, 1, 0));
    write_instruction(4, build_instruction(OP_HALT, 0, 0));

    // 3. Run the Pipeline
    excuteMemory();

    // 4. Verify Results
    printf("\n--- Simulation Complete ---\n");
    printf("Register 1: %d (Expected: 25)\n", read_gprs(1));
    printf("Register 2: %d (Expected: 15)\n", read_gprs(2));
    printf("Data Memory[0]: %d (Expected: 25)\n", read_data(0));
    
    // Print ALU flags
    printf("Final ALU Flags: ");
    printFlags();

    return 0;
}