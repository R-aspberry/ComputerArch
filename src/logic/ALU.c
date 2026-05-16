#include <stdint.h>
#include <stdio.h>
#include "../hardware/registerFile.h"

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
    if ((op1 > 0 && op2 < 0 && (int8_t)(op1 - op2) < 0) ||
        (op1 < 0 && op2 > 0 && (int8_t)(op1 - op2) > 0)) {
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
    carry = ((uint8_t)op1 < (uint8_t)op2); //NO CARRY IN SUBTRACTION, CARRY FLAG IS BORROW FLAG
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

int8_t shl_circ(int8_t op, int shift){
    uint8_t u = (uint8_t)op;
        callUpdates();

    return (int8_t)(((u << shift) | (u >> (8 - shift))) & 0xFF);
}

int8_t shr_circ(int8_t op, int shift){
    uint8_t u = (uint8_t)op;
        callUpdates();

    return (int8_t)(((u >> shift) | (u << (8 - shift))) & 0xFF);
}

//only for testing, delete if u want :D
/*
int main() {

    printf("========== ADD TESTS ==========\n");
    printf("100 + 50 = %d\n", add(100, 50));
    printFlags();

    printf("\n50 + (-50) = %d\n", add(50, -50));
    printFlags();

    printf("\n120 + 120 = %d\n", add(1, 120));
    printFlags();

    printf("\n-100 + (-40) = %d\n", add(-100, -40));
    printFlags();

    printf("\n========== SUB TESTS ==========\n");
    printf("100 - 50 = %d\n", subtract(100, 50));
    printFlags();

    printf("\n50 - 50 = %d\n", subtract(50, 50));
    printFlags();

    printf("\n50 - 100 = %d\n", subtract(50, 100));
    printFlags();

    printf("\n-120 - 20 = %d\n", subtract(-120, 20));
    printFlags();

    printf("\n========== MULTIPLY TESTS ==========\n");
    printf("10 * 5 = %d\n", multiply(10, 5));
    printf("-10 * 5 = %d\n", multiply(-10, 5));
    printf("-10 * -10 = %d\n", multiply(-10, -10));

    printf("\n========== AND TESTS ==========\n");
    printf("12 & 10 = %d\n", and(12, 10));
    printf("15 & 7 = %d\n", and(15, 7));

    printf("\n========== XOR TESTS ==========\n");
    printf("12 XOR 10 = %d\n", eor(12, 10));
    printf("15 XOR 7 = %d\n", eor(15, 7));

    printf("\n========== SHIFT LEFT CIRCULAR TESTS ==========\n");
    printf("100 circular left shift by 2 = %d\n", shl_circ(100, 2));
    printf("15 circular left shift by 3 = %d\n", shl_circ(15, 3));

    printf("\n========== SHIFT RIGHT CIRCULAR TESTS ==========\n");
    printf("100 circular right shift by 2 = %d\n", shr_circ(100, 2));
    printf("15 circular right shift by 3 = %d\n", shr_circ(15, 3));

    return 0;
}

*/