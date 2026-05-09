#include <stdint.h>

struct HardwareMemory* mem; // Global pointer to the memory

struct HardwareMemory {
    
    int16_t instruction_memory[1024];

    int8_t data_memory[2048];
    
};

void init_memory() {
    for(int i = 0; i < 1024; i++) {
        mem->instruction_memory[i] = 0;
    }
    for(int i = 0; i < 2048; i++) {
        mem->data_memory[i] = 0;
    }
}