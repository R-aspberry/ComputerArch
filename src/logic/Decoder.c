#include "decoder.h"

struct DecodedInstruction decoded_inst = {.stage = 0 };

int16_t fetch_instruction() {
    int16_t instruction = mem->instruction_memory[rf->PC]; // Fetch the instruction from memory using the program counter
    increment_pc(); // Increment the program counter to point to the next instruction
    
    return instruction;
}

void decode_instruction(int16_t instruction) {
        // make decode take an instruction that resukts from fetch... kda we will call decode w heya ta3mel kol 7aga which doesnt make sense

    //int16_t instruction = fetch_instruction(); // Fetch the instruction from memory using the program counter

    decoded_inst = (struct DecodedInstruction*)malloc(sizeof(struct DecodedInstruction)); // Global struct to hold the decoded instruction

    decoded_inst->opcode = (instruction >> 12) & 0xF; // Extract the top 4 bits for opcode
    decoded_inst->R1 = (instruction >> 6) & 0x3F; // Extract the middle 6 bits for R1
    decoded_inst->R2 = instruction & 0x3F; // Extract the last 6 bits for R2
    decoded_inst->immediate = instruction & 0x3F; // Extract the last 6 bits for immediate value
    decoded_inst->stage = 1; // Initialize the stage to 1 (decode stage)
}
