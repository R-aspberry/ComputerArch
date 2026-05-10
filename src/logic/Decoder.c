#include <stdio.h>
#include <stdint.h>
#include "../hardware/Memory.c"
#include "../hardware/RegisterFile.c"

//Global variables for decoded fields — opcode, R1, R2, immediate as globals will break
//the pipeline badly. When 3 instructions are in the pipeline simultaneously
// they'll overwrite each other Use a struct instead

/* struct DecodedInstruction {
    int opcode;
    int R1;
    int R2;
    int immediate;
};

struct DecodedInstruction decoded_inst; // Global struct to hold the decoded instruction
*/
int opcode; // Global variable to hold the decoded opcode
int R1; // Global variable to hold the first register operand
int R2; // Global variable to hold the second register operand
int immediate; // Global variable to hold the immediate value

void decode_instruction() {
    int16_t instruction = mem->instruction_memory[rf->PC]; // Fetch the instruction from memory using the program counter
    increment_pc(); // Increment the program counter to point to the next instruction

    opcode = (instruction >> 12) & 0xF; // Extract the top 4 bits for opcode
    R1 = (instruction >> 6) & 0x3F; // Extract the middle 6 bits for R1
    R2 = instruction & 0x3F; // Extract the last 6 bits for R2
    immediate = instruction & 0x3F; // Extract the last 6 bits for immediate value
}

//i think increment_pc() should be in the fetch not here -laila
