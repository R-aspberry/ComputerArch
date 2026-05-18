#include "decoder.h"

Instruction* decoded_inst= NULL;

Instruction* fetch_instruction() {
    int16_t instruction = read_instruction(rf->PC); // Fetch the instruction from memory using the program counter
    if(instruction == 0) { // Assuming 0 means no more instructions to fetch
        return NULL;
    }
        Instruction* inst = malloc(sizeof( Instruction));
        inst->instruction = instruction;
        inst->original_pc = rf->PC ;
        increment_pc(); // Increment the program counter to point to the next instruction
         // Store the original PC for use in branch instructions
    return inst;
}

void decode_instruction(Instruction* instruction) {

    instruction->opcode = (instruction->instruction >> 12) & 0xF; // Extract the top 4 bits for opcode
    instruction->R1 = (instruction->instruction >> 6) & 0x3F; // Extract the middle 6 bits for R1
    instruction->R2 = instruction->instruction & 0x3F; // Extract the last 6 bits for R2
    // must extend sign

    instruction->immediate = (int8_t)((instruction->instruction & 0x3F) << 2) >> 2;
    if (instruction->opcode == OP_SLC || instruction->opcode == OP_SRC) {
        instruction->immediate = (instruction->instruction & 0x3F);
    }
    instruction->R1_val = read_gprs(instruction->R1); // Read the value of R1 from the register file
    instruction->R2_val = read_gprs(instruction->R2); // Read the value of R2 from the register file
    instruction->instruction = instruction->instruction; // Store the original instruction for later use in execution stage
    uint8_t opcode = instruction->opcode;
    if(opcode == OP_MOVI || opcode == OP_BEQZ || opcode == OP_ANDI || opcode == OP_SLC || opcode == OP_SRC ) {
        gui_log("Decoded instruction -> Opcode: %d, R%d (Value read from GPR): %d, Immediate: %d\n", 
        instruction->opcode, instruction->R1, instruction->R1_val, instruction->immediate);    
    }
    else if(opcode == OP_LDR || opcode == OP_STR) {
        gui_log("Decoded instruction -> Opcode: %d, R%d (Value read from GPR): %d, Memory Address: %d\n", 
        instruction->opcode, instruction->R1, instruction->R1_val, instruction->immediate);    
    } 
    else{
        gui_log("Decoded instruction -> Opcode: %d, R%d (Value read from GPR): %d, R%d (Value read from GPR): %d\n", 
        instruction->opcode, instruction->R1, instruction->R1_val, instruction->R2, instruction->R2_val);
    }
    
}
