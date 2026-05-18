#ifndef PIPELINE_H
#define PIPELINE_H
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../hardware/memory.h"
#include "../hardware/registerFile.h"
#include "alu.h"
#include "decoder.h"
#include <stdbool.h>

extern void gui_log(const char *format, ...);

extern Instruction* FE;
extern Instruction* DE;
extern Instruction* EX;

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
           


extern bool execute_single_cycle();
void execute_instruction(Instruction * instruction);
int8_t perform_alu_operation(uint8_t opcode, int8_t R1, int8_t R2);
void flush();
 


#endif
