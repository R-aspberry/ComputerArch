#ifndef PIPELINE_H
#define PIPELINE_H
#include <stdio.h>
#include <string.h>
#include <cstdint>


struct Instruction {
    int stage;
    int16_t instruction;
    uint8_t opcode;     
    int8_t R1;        
    int8_t R2;         
    int8_t immediate;   
};



#endif
