#ifndef MEMORY_H
#define MEMORY_H

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define INSTRUCTION_MEMORY_SIZE 1024
#define DATA_MEMORY_SIZE 2048


struct HardwareMemory {
    uint16_t instruction_memory[1024];  // 1024 x 16-bit instructions
    int8_t data_memory[2048];          // 2048 x 8-bit data bytes
};

extern struct HardwareMemory* mem;

void init_memory(void);

uint16_t read_instruction(uint16_t address);
void write_instruction(uint16_t address, uint16_t value);

int8_t read_data(uint16_t address);
void write_data(uint16_t address, int8_t value);

#endif