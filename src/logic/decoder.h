#ifndef DECODER_H
#define DECODER_H

#include "../hardware/memory.h"
#include "../hardware/registerFile.h"

extern void gui_log(const char *format, ...);

#define OP_ADD  0
#define OP_SUB  1
#define OP_MUL  2
#define OP_MOVI 3
#define OP_BEQZ 4
#define OP_ANDI 5
#define OP_EOR  6
#define OP_BR   7
#define OP_SLC  8
#define OP_SRC  9
#define OP_LDR  10
#define OP_STR  11
#define OP_HLT  15

typedef struct {
    int16_t instruction;
    uint8_t opcode;     
    int8_t R1;        
    int8_t R2;         
    int8_t immediate;   
    int8_t R1_val;
    int8_t R2_val;
    int16_t original_pc;
} Instruction;

extern Instruction* decoded_inst;

Instruction* fetch_instruction();
void decode_instruction(Instruction* instruction);

#endif