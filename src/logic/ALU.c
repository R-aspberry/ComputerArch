#include "alu.h"
// Arithmetic/Logic & Flag calculations
// ...implementation details...
//Arithmetic and Logic Part    

//i think we need to make them all return int8_t  but im not sure signed or unsigned 
int add(int op1, int op2){
    return op1 + op2; 
}
int subtract(int op1, int op2){
    return op1 - op2;
}

int multiply(int op1, int op2){
    return op1 * op2;
}

int and(int op1, int op2){
    return op1 & op2;
}

int eor(int op1, int op2){   //salma this is xnor i think xor is just op1 ^ op2
    return (~op1 & op2) | (op1 & ~op2);
}
//the shifts are based on registers being 8 bits. 
//should I use 32 because that is the size of the int?
int shl_circ(int op, int shift){
    int remain = 8-shift;
    return (op<<shift) | (op>>remain);
}

int shr_circ(int op, int shift){
    int remain = 8-shift;
    return (op>>shift) | (op<<remain);
}

//Flag Calculation Part (minus overflow) 
int zeroFlag(int op){
return op == 0;
}

int negativeFlag(int op){
    return op < 0; 
}

//TODO: Overflow and Carry Flags. Sign is just an XOR of these two 
//I just need to know the data type. Is it 32-bit ints and I will just look at bit 9 
//to know if overflow occured assuming 8 bits? 

