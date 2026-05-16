#include "memory.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

struct HardwareMemory* mem = NULL;

void init_memory(void) {
    mem = (struct HardwareMemory*)malloc(sizeof(struct HardwareMemory));
    
    // Initialize instruction memory to 0
    for (int i = 0; i < 1024; i++) {
        mem->instruction_memory[i] = 0;
    }
    
    // Initialize data memory to 0
    for (int i = 0; i < 2048; i++) {
        mem->data_memory[i] = 0;
    }
}

uint16_t read_instruction(uint16_t address) {
    if (address >= 1024 || address < 0) {
        printf("Error: Instruction address %d out of bounds (0-1023)\n", address);
        return 0;
    }
    return mem->instruction_memory[address];
}

void write_instruction(uint16_t address, uint16_t value) {
    if (address >= 1024 || address < 0) {
        printf("Error: Instruction address %d out of bounds (0-1023)\n", address);
        return;
    }
    mem->instruction_memory[address] = value;
}

int8_t read_data(uint16_t address) {
    if (address >= 2048 || address < 0) {
        printf("Error: Data address %d out of bounds (0-2047)\n", address);
        return 0;
    }
    return mem->data_memory[address];
}
 
void write_data(uint16_t address, int8_t value) {
    if (address >= 2048 || address < 0) {
        printf("Error: Data address %d out of bounds (0-2047)\n", address);
        return;
    }
    mem->data_memory[address] = value;
}

void print_memory() {
    printf("Instruction Memory:\n");
    for (int i = 0; i < 1024; i++) {
        printf("Addr %3d: 0x%04X\n", i, mem->instruction_memory[i]);
    }
    
    printf("\nData Memory:\n");
    for (int i = 0; i < 2048; i++) {
        printf("Addr %3d: 0x%02X\n", i, mem->data_memory[i]);
    }
}