#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "../hardware/memory.h"
#include "../hardware/registerFile.h"
#include "parser.h"
#include "alu.h"
#include "pipeline.h" 

void excuteMemory(){
    struct Instruction instructionMemory[INSTRUCTION_MEMORY_SIZE];
    while(1){
        int16_t instruction = fetch_instruction();
        if(instruction == 0){
            break; // Exit the loop if a halt instruction (0) is encountered
        }
        struct Instruction* inst = malloc(sizeof(struct Instruction));
        inst->stage = 1;
        inst->instruction = instruction;
        decode_instruction(instruction);


    }
}