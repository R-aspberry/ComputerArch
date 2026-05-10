#ifndef DECODER_H
#define DECODER_H

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "../hardware/Memory.c"
#include "../hardware/RegisterFile.c"


struct DecodedInstruction {
    int opcode;
    int R1;
    int R2;
    int immediate;
};


extern struct DecodedInstruction* decoded_inst;

int16_t fetch_instruction();
void decode_instruction();

#endif