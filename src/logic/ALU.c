#include <stdint.h>
#include <stdio.h>
#include "alu.h"

int zeroFlag = 0;
int negativeFlag = 0;
int overflow = 0;
int carry = 0;
int sign = 0;

void callUpdates(){   
    update_z(zeroFlag);
    update_n(negativeFlag);
    update_v(overflow);
    update_c(carry);
    update_s(sign);

    printFlags();
    print_sreg();
}   

int calc_overflowAdd(int8_t op1, int8_t op2)
{
    // overflow occurs if two positive numbers yield a negative result or two negative numbers yield a positive result

    int8_t result = (int8_t)(op1 + op2);
    if ((op1 > 0 && op2 > 0 && (result < 0)) ||
        (op1 < 0 && op2 < 0 && (result > 0)))
    {
        return 1;
    }
    if (result == 0 && (op1 != op2*-1)) //op1 and op2 same value diff signs
    {
        return 1;
    }
    return 0;
}

int calc_overflowSub(int8_t op1, int8_t op2)
{
    // op1-op2, v is 1 if res is SAMEE of op2

    int8_t result = (int8_t)(op1 - op2);
    if ((op1 > 0 && op2 < 0 && result < 0) ||
        (op1 < 0 && op2 > 0 && result > 0))
    {
        return 1;
    }
    if (result == 0 && (op1 != op2))
    {
        return 1;
    }
    return 0;
}

void printFlags()
{   printf("C=%d  V=%d N=%d S=%d Z=%d\n",
           carry, overflow, negativeFlag, sign, zeroFlag);
}

int8_t add(int8_t op1, int8_t op2){ 
    int8_t result = op1 + op2;   

    zeroFlag = (result == 0);
    negativeFlag = (result < 0);
    overflow = calc_overflowAdd(op1, op2);
    uint16_t temp = (uint8_t)op1 + (uint8_t)op2;
    carry = (temp & (1 << 8)) != 0;
    sign = negativeFlag ^ overflow;
    callUpdates();

    return (int8_t)result;
    
}

int8_t subtract(int8_t op1, int8_t op2){
    int8_t result = op1 - op2;

    zeroFlag = (result == 0);
    negativeFlag = (result < 0);
    overflow = calc_overflowSub(op1, op2);
    sign = negativeFlag ^ overflow;
    callUpdates();

    return (int8_t)result;
}

int8_t multiply(int8_t op1, int8_t op2){
    int8_t result = op1 * op2;   
    negativeFlag = (result < 0);
    zeroFlag = (result == 0);
    callUpdates();

    return (int8_t)result;
}

int8_t and(int8_t op1, int8_t op2){  
    int8_t result = op1 & op2;   
    negativeFlag = (result < 0);
    zeroFlag = (result == 0);
        callUpdates();

    return (int8_t)result;
}

int8_t eor(int8_t op1, int8_t op2){
    int8_t result = op1 ^ op2;   
    negativeFlag = (result < 0);
    zeroFlag = (result == 0);
        callUpdates();

    return (int8_t)result;
}

int8_t shl_circ(int8_t op, int shift)
{
    uint8_t u = (uint8_t)op;
    if(shift>8 || shift<0){
        printf("The shift amount is out of bound.\n");
        return op;
    }
    int8_t result = (int8_t)(((u << shift) | (u >> (8 - shift))) & 0xFF);
    zeroFlag = (result == 0);
    negativeFlag = (result < 0);
    callUpdates();

    return result;
}

int8_t shr_circ(int8_t op, int shift)
{
    uint8_t u = (uint8_t)op;
    if(shift>8 || shift<0){
        printf("The shift amount is out of bound.\n");
        return op;
    }
    int8_t result = (int8_t)(((u >> shift) | (u << (8 - shift))) & 0xFF);
    zeroFlag = (result == 0);
    negativeFlag = (result < 0);
    callUpdates();

    return result;
}



