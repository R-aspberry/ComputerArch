#include "registerFile.h"


struct RegisterFile* rf; // Global pointer to the register file

void init_register_file() {
    rf = (struct RegisterFile*)malloc(sizeof(struct RegisterFile));

    for(int i = 0; i < 64; i++) {
        rf->GPRS[i] = 0;
    }
    rf->SREG = 0;
    rf->PC = 0;
}

void write_gprs(int index, int8_t value) {
    if (index < 0 || index > 63) {
        printf("Error: Register index %d out of bounds.\n", index);
        return;
    }
    
    if (index == 0) {  //zero register stays 0
        return; 
    }
    
    rf->GPRS[index] = value;
}

int8_t read_gprs(int index) {
    if (index < 0 || index > 63) {
        printf("Error: Register index %d out of bounds.\n", index);
        return 0;
    }
    return rf->GPRS[index];
}

void update_c(int c) {
    if (c) {
        rf->SREG |= (1 << 4); // Set bit 4
    } else {
        rf->SREG &= ~(1 << 4); // Clear bit 4
    }
}

void update_v(int v) {
    if (v) {
        rf->SREG |= (1 << 3); // Set bit 3
    } else {
        rf->SREG &= ~(1 << 3); // Clear bit 3
    }
}

void update_n(int n) {
    if (n) {
        rf->SREG |= (1 << 2); // Set bit 2
    } else {
        rf->SREG &= ~(1 << 2); // Clear bit 2
    }
}

void update_s(int s) {
    if (s) {
        rf->SREG |= (1 << 1); // Set bit 1
    } else {
        rf->SREG &= ~(1 << 1); // Clear bit 1
    }
}

void update_z(int z) {
    if (z) {
        rf->SREG |= (1 << 0); // Set bit 0
    } else {
        rf->SREG &= ~(1 << 0); // Clear bit 0
    }
}

void increment_pc() {
    rf->PC += 1;
}

void increment_pc_spec(int8_t offset) {
    increment_pc(); // Move to the next instruction first
    rf->PC += offset;
}

void set_pc(int16_t new_pc) {
    rf->PC = new_pc;
}