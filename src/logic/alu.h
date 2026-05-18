#ifndef ALU_H
#define ALU_H

#include <stdint.h>
#include "../hardware/registerFile.h"

extern void gui_log(const char *format, ...);

extern int zeroFlag;
extern int negativeFlag;
extern int overflow;
extern int carry;
extern int sign;


int calc_overflowAdd(int8_t op1, int8_t op2);
int calc_overflowSub(int8_t op1, int8_t op2);

void callUpdates();

void printFlags();


int8_t add(int8_t op1, int8_t op2);
int8_t subtract(int8_t op1, int8_t op2);
int8_t multiply(int8_t op1, int8_t op2);
int8_t and(int8_t op1, int8_t op2);
int8_t eor(int8_t op1, int8_t op2);
int8_t shl_circ(int8_t op, int shift);
int8_t shr_circ(int8_t op, int shift);

#endif