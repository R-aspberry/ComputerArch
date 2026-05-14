#ifndef DECODER_H
#define DECODER_H

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "../hardware/memory.h"
#include "../hardware/registerFile.h"


typedef struct DecodedInstruction {  //why int why not uint8_t to keep it binary... can int do the same??
    int opcode; 
    int R1;
    int R2;
    int immediate;
    int stage = 0;
};

/*struct DecodedInstruction {
    uint8_t opcode;     
    uint8_t R1;        
    uint8_t R2;         
    int8_t immediate;   
};*/


extern struct DecodedInstruction* decoded_inst;

int16_t fetch_instruction();
void decode_instruction();

#endif