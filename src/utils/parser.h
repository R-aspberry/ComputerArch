#ifndef PARSER_H
#define PARSER_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define INSTRUCTION_MEMORY_SIZE 1024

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

#define OPCODE_SHIFT 12  //raghad i chnaged this from 10 to 12 because 4 bits for opcode
#define R1_SHIFT     6

int get_opcode(const char* mnemonic);
int get_register_number(const char* reg_str);
void trim_whitespace(char* str);
void remove_comments(char* line);
void normalize_separators(char* str);
int parse_assembly_file(const char* filename);

#endif