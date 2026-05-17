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

int calc_overflowAdd(int8_t op1, int8_t op2){
    //overflow occurs if two positive numbers yield a negative result or two negative numbers yield a positive result
    if ((op1 > 0 && op2 > 0 && (int8_t)(op1 + op2) < 0) ||
        (op1 < 0 && op2 < 0 && (int8_t)(op1 + op2) > 0)) {
        return 1;
    }
    return 0;
}

int calc_overflowSub(int8_t op1, int8_t op2){
    //overflow occurs if a positive number minus a negative number yields a negative result or a negative number minus a positive number yields a positive result
    if ((op1 > 0 && op2 < 0 && (int8_t)(op1 - op2) > 0) ||   //op1-op2, v is 1 if res is opposite of op2
        (op1 < 0 && op2 > 0 && (int8_t)(op1 - op2) < 0)) {   
        return 1;
    }
    return 0;
}

void printFlags() {
    printf("ZF=%d NF=%d OF=%d CF=%d SF=%d\n",
           zeroFlag, negativeFlag, overflow, carry, sign);
}

int8_t add(int8_t op1, int8_t op2){  //changed from 16 to 8 bits to store in register 
    int8_t result = op1 + op2;   

    zeroFlag = (result == 0);
    negativeFlag = (result < 0);
    overflow = calc_overflowAdd(op1, op2);
    carry = ((uint8_t)op1 + (uint8_t)op2) > 255;  // i dont undersatnd why not make it like the description??? 
    //uint16_t temp = (uint8_t)op1 + (uint8_t)op2;
    //carry = (temp & (1 << 8)) != 0;
    sign = negativeFlag ^ overflow;
    callUpdates();

    return (int8_t)result;
    
}

int8_t subtract(int8_t op1, int8_t op2){
    int8_t result = op1 - op2;

    zeroFlag = (result == 0);
    negativeFlag = (result < 0);
    overflow = calc_overflowSub(op1, op2);
    //carry = ((uint8_t)op1 < (uint8_t)op2); //NO CARRY IN SUBTRACTION, CARRY FLAG IS BORROW FLAG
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

int8_t and(int8_t op1, int8_t op2){    //and immediatie???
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

int8_t shl_circ(int8_t op, int shift) {    //not sure of them rasy wag3ani bas ektana3t shwaya
    shift = shift % 8;
    if (shift < 0) {
        shift += 8; 
    }

    uint8_t u = (uint8_t)op;
    
    callUpdates();
    uint8_t result = (u << shift) | (u >> (8 - shift));
    
    return (int8_t)result;
}

int8_t shr_circ(int8_t op, int shift) {
    shift = shift % 8;
    if (shift < 0) {
        shift += 8; 
    }
    uint8_t u = (uint8_t)op;
    callUpdates();
    uint8_t result = (u >> shift) | (u << (8 - shift));
    
    return (int8_t)result;
}




