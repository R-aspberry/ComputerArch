#ifndef ALU_H
#define ALU_H

#include <stdint.h>

int add(int op1, int op2);
int subtract(int op1, int op2);
int multiply(int op1, int op2);
int and(int op1, int op2);
int eor(int op1, int op2);
int shl_circ(int op, int shift);
int shr_circ(int op, int shift);

int zeroFlag(int op);
int negativeFlag(int op);


#endif