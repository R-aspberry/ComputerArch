#ifndef MEMORY_H
#define MEMORY_H

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define INSTRUCTION_MEMORY_SIZE 1024


struct HardwareMemory {
    uint16_t instruction_memory[1024];  // 1024 x 16-bit instructions
    uint8_t data_memory[2048];          // 2048 x 8-bit data bytes
};

extern struct HardwareMemory* mem;

void init_memory(void);

// Instruction memory access
uint16_t read_instruction(uint16_t address);
void write_instruction(uint16_t address, uint16_t value);

// Data memory access (byte-addressable)
uint8_t read_data(uint16_t address);
void write_data(uint16_t address, uint8_t value);

// For loading 16-bit values from two consecutive bytes (if needed)
uint16_t read_data_word(uint16_t address);

#endif