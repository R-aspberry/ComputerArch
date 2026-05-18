#include "memory.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

struct HardwareMemory* mem = NULL;

// New helper function to create binary strings for the GUI
void get_binary_string(uint16_t value, int bits, char* buffer) {
    for (int i = 0; i < bits; i++) {
        buffer[i] = ((value >> (bits - 1 - i)) & 1) ? '1' : '0';
    }
    buffer[bits] = '\0';
}

void init_memory(void) {
    mem = (struct HardwareMemory*)malloc(sizeof(struct HardwareMemory));
    if (mem == NULL) {
        gui_log("Error: Failed to allocate memory for HardwareMemory.\n");
        exit(EXIT_FAILURE);
    }

    // Initialize instruction memory to 0
    for (int i = 0; i < 1024; i++) {
        mem->instruction_memory[i] = 0;
    }

    // Initialize data memory to 0
    for (int i = 0; i < 2048; i++) {
        mem->data_memory[i] = 0;
    }
}

// uint16_t read_instruction(uint16_t address) {
//     if (address >= 1024 || address < 0) {
//         gui_log("Error: Instruction address %d out of bounds (0-1023)\n", address);
//         return 0;
//     }
//     if(mem->instruction_memory[address] == 0) {
//         gui_log("No instruction found at memory address %d value read: ", address);
//         print_binary(mem->instruction_memory[address], 16);
//         gui_log("\n");
//     } 
//     else {
//     gui_log("Instruction ");
//     print_binary(mem->instruction_memory[address], 16);
//     gui_log(" read from memory address %d \n", address);
//     }

//     return mem->instruction_memory[address];
// }

uint16_t read_instruction(uint16_t address) {
    if (address >= 1024 || address < 0) return 0;
    
    char bin_str[17];
    get_binary_string(mem->instruction_memory[address], 16, bin_str);
    
    if(mem->instruction_memory[address] == 0) {
        gui_log("No instruction found at memory address %d value read: %s\n", address, bin_str);
    } else {
        gui_log("Instruction %s read from memory address %d\n", bin_str, address);
    }
    return mem->instruction_memory[address];
}

// // void write_instruction(uint16_t address, uint16_t value) {
//     if (address >= 1024 || address < 0) {
//         gui_log("Error: Instruction address %d out of bounds (0-1023)\n", address);
//         return;
//     }
//     mem->instruction_memory[address] = value;
//     gui_log("Instruction ");
//     print_binary(value, 16);
//     gui_log(" written to memory address %d \n", address);
// }

void write_instruction(uint16_t address, uint16_t value) {
    if (address >= 1024 || address < 0) return;
    mem->instruction_memory[address] = value;
    
    char bin_str[17];
    get_binary_string(value, 16, bin_str);
    gui_log("Instruction %s written to memory address %d\n", bin_str, address);
}

int8_t read_data(uint16_t address) {
    if (address >= 2048 || address < 0) {
        gui_log("Error: Data address %d out of bounds (0-2047)\n", address);
        return 0;
    }
    gui_log("Data ");
    print_binary((uint8_t)mem->data_memory[address], 8);
    gui_log(" read from memory address %d \n", address);
    return mem->data_memory[address];
    
}
 
void write_data(uint16_t address, int8_t value) {
    if (address >= 2048 || address < 0) {
        gui_log("Error: Data address %d out of bounds (0-2047)\n", address);
        return;
    }
    mem->data_memory[address] = value;
    gui_log("Data ");
    print_binary(value, 8);
    gui_log(" written to memory address %d \n", address);
}

// void print_binary(uint16_t value, int bits) {

//     for (int i = bits - 1; i >= 0; i--) {
//         gui_log("%d", (value >> i) & 1);
//     }
// }

void print_binary(uint16_t value, int bits) {
    // +1 for the null terminator
    char binary_str[bits + 1];

    for (int i = bits - 1; i >= 0; i--) {
        binary_str[bits - 1 - i] = ((value >> i) & 1) ? '1' : '0';
    }

    binary_str[bits] = '\0';  // Null-terminate the string

    gui_log("%s", binary_str);
}

void print_memory() {
    printf("Instruction Memory:\n");
    int entries_per_row_inst = 5; 
    for (int i = 0; i < 1024; i++) {
        printf("[0x%03X - %4d] ", i, i);
        print_binary(mem->instruction_memory[i], 16);
        printf("   "); 
        
        if ((i + 1) % entries_per_row_inst == 0) {
            printf("\n");
        }
    }
    if (1024 % entries_per_row_inst != 0) printf("\n");
    
    printf("\nData Memory:\n");
    int entries_per_row_data = 6;
    for (int i = 0; i < 2048; i++) {
        printf("[0x%03X - %4d] ", i, i);
        print_binary((uint8_t)mem->data_memory[i], 8); 
        printf("   "); 
        
        if ((i + 1) % entries_per_row_data == 0) {
            printf("\n");
        }
    }
    if (2048 % entries_per_row_data != 0) printf("\n");
}

/*
int main()
{
    init_memory();
    
    write_instruction(0, 0b0100101010101001); 
    write_instruction(1, 0b0001001000110100); 
    write_instruction(2, 0b1111111111111111); 
    write_instruction(3, 0b0000000000000000); 
    write_instruction(4, 0b0111111000000000); 

    write_data(0, 0b00010010); 
    write_data(1, 0b00110100); 
    write_data(2, 0b01010110); 
    write_data(3, 0b01111000); 

    read_instruction(0);
    read_instruction(1);
    read_instruction(2);
    read_data(0);
    read_data(1);
    read_data(2);

   print_memory();

    return 0;
}  */