#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "../hardware/memory.h"
#include "../hardware/registerFile.h"
#include "parser.h"
#include "alu.h"
#include "pipeline.h"
#include "decoder.h"


void execute_instruction(Instruction* instruction);
int8_t perform_alu_operation(uint8_t opcode, int8_t R1, int8_t R2);


void excuteMemory(){
    printf("[Pipeline] Starting memory execution...\n");
    Instruction* FE = NULL;
    Instruction* DE = NULL;
    Instruction* EX = NULL;  

    while(1){
        printf("[Pipeline] Fetching instruction...\n");
        Instruction* fetched_instruction = fetch_instruction();
        if(fetched_instruction == NULL && FE == NULL && DE == NULL && EX == NULL){
            printf("[Pipeline] No instructions left to process. Exiting...\n");
            break;
        }

        if(DE != NULL){
            printf("[Pipeline] Decoding instruction...\n");
            decode_instruction(DE);
            free(DE);
            DE = NULL;
        }

        if(EX != NULL){
            printf("[Pipeline] Executing instruction...\n");
            execute_instruction(EX);
            free(EX);
            EX = NULL;
        }

        EX = DE;
        DE = FE;
        FE = fetched_instruction;
    }

    printf("[Pipeline] Memory execution complete.\n");
}

void execute_instruction(Instruction* instruction) {
    printf("[Pipeline] Executing instruction with opcode: %d\n", instruction->opcode);
    uint8_t opcode = instruction->opcode;
    if(opcode == OP_ADD || opcode == OP_SUB || opcode == OP_MUL || opcode == OP_EOR) {
        int result = perform_alu_operation(opcode, read_gprs(instruction->R1), read_gprs(instruction->R2));
        printf("[Pipeline] ALU operation result: %d\n", result);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_MOVI) {
        printf("[Pipeline] Moving immediate value %d to register %d\n", instruction->immediate, instruction->R1);
        write_gprs(instruction->R1, instruction->immediate);
    }
    else if(opcode == OP_BEQZ) {
        if(read_gprs(instruction->R1) == 0) {
            printf("[Pipeline] Branching as register %d is zero\n", instruction->R1);
            // increment_pc_spec(instruction->immediate);
        }
    }
    else if(opcode == OP_ANDI) {
        int result = and(read_gprs(instruction->R1), instruction->immediate);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_SLC) {
        int result = shl_circ(read_gprs(instruction->R1), instruction->immediate);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_SRC) {
        int result = shr_circ(read_gprs(instruction->R1), instruction->immediate);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_LDR) {
        int address = instruction->immediate;
        int value = read_data(address);
        write_gprs(instruction->R1, value);
    }
    else if(opcode == OP_STR) {
        int address = instruction->immediate;
        int value = read_gprs(instruction->R1);
        write_data(address, value);
    }
}

int8_t perform_alu_operation(uint8_t opcode, int8_t R1, int8_t R2) {
    switch(opcode) {
        case OP_ADD:
            return add(R1, R2);
        case OP_SUB:
            return subtract(R1, R2);
        case OP_MUL:
            return multiply(R1, R2);
        case OP_EOR:
            return eor(R1, R2);
        default:
            printf("Unknown opcode: %d\n", opcode);
            return 0;
    }
}

