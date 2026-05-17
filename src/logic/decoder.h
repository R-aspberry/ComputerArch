#ifndef DECODER_H
#define DECODER_H

#include "../hardware/memory.h"
#include "../hardware/registerFile.h"


typedef struct {
    //int stage;
    int16_t instruction;
    uint8_t opcode;     
    int8_t R1;        
    int8_t R2;         
    int8_t immediate;   
    int8_t R1_val;
    int8_t R2_val;
} Instruction;

extern Instruction* decoded_inst;

Instruction* fetch_instruction();
void decode_instruction(Instruction* instruction);

#endif