#ifndef DECODER_H
#define DECODER_H

#include "pipeline.h"
#include "../hardware/memory.h"
#include "../hardware/registerFile.h"


// struct DecodedInstruction {  //why int why not uint8_t to keep it binary... can int do the same??
//     int opcode; 
//     int R1;
//     int R2;
//     int immediate;
// };

/*struct DecodedInstruction {
    uint8_t opcode;     
    int8_t R1;        
    int8_t R2;         
    int8_t immediate;   
};*/

// typedef struct Instruction {
//     int stage;
//     int16_t instruction;
//     uint8_t opcode;     
//     int8_t R1;        
//     int8_t R2;         
//     int8_t immediate;   
    
// };

typedef struct {
    int stage;
    int16_t instruction;
    uint8_t opcode;     
    int8_t R1;        
    int8_t R2;         
    int8_t immediate;   
} Instruction;

extern Instruction* decoded_inst;

Instruction* fetch_instruction();
void decode_instruction(Instruction* instruction);

#endif