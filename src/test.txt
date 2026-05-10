// Package 3 — Comprehensive Test Program
// Tests all 12 instructions and key edge cases
//
// WHAT THIS PROGRAM DOES (step by step):
//
//  [0]  MOVI R1 10        R1 = 10
//  [1]  MOVI R2 5         R2 = 5
//  [2]  ADD  R3 R1        R3 = R3 + R1 = 0 + 10 = 10   → tests ADD, C flag, Z=0, N=0
//  [3]  SUB  R3 R2        R3 = R3 - R2 = 10 - 5 = 5    → tests SUB, V flag
//  [4]  MUL  R3 R2        R3 = R3 * R2 = 5  * 5 = 25   → tests MUL
//  [5]  ANDI R3 15        R3 = R3 & 15  = 25 & 0x0F = 9  → tests ANDI  (25=0b00011001, 15=0b00001111 → 9)
//  [6]  MOVI R4 9
//  [7]  EOR  R3 R4        R3 = R3 ^ R4 = 9 ^ 9 = 0     → tests EOR, Z flag = 1
//  [8]  SLC  R1 2         R1 = SLC(10, 2) = circular left shift 10 by 2
//                              10 = 0b00001010 → SLC2 → 0b00101000 = 40
//  [9]  SRC  R1 2         R1 = SRC(40, 2) = circular right shift 40 by 2
//                              40 = 0b00101000 → SRC2 → 0b00001010 = 10  (back to original)
// [10]  MOVI R5 7         R5 = 7
// [11]  STR  R5 0         MEM[0] = 7    → tests STR
// [12]  LDR  R6 0         R6 = MEM[0] = 7  → tests LDR
// [13]  MOVI R7 0         R7 = 0  (used for BEQZ)
// [14]  BEQZ R7 2         R7==0 → branch to 14+1+2=17  → tests BEQZ taken
//                              (instructions 15 and 16 should be FLUSHED)
// [15]  MOVI R10 99       SHOULD BE FLUSHED — never executed
// [16]  MOVI R11 88       SHOULD BE FLUSHED — never executed
// [17]  MOVI R8 3         R8 = 3  (first instruction after branch)
// [18]  MOVI R9 1
// [19]  BEQZ R8 1         R8 != 0 → branch NOT taken, continues to [20]
// [20]  ADD  R8 R9        R8 = R8 + R9 = 3 + 1 = 4
// [21]  MOVI R20 0        R20 = 0 (high byte for BR address)
// [22]  MOVI R21 25       R21 = 25 (low byte for BR address)
// [23]  BR   R20 R21      PC = R20||R21 = 0x0019 = 25  → tests BR (unconditional jump)
//                              (instructions after BR are flushed)
// [24]  MOVI R15 55       SHOULD BE FLUSHED
// [25]  MOVI R16 0        R16 = 0, used as counter for end
// [26]  ADD  R16 R9       R16 = 0 + 1 = 1   → tests forwarding: R9 written at [20]
//
// Expected final register values (if all goes right):
//   R1=10, R2=5, R3=0, R4=9, R5=7, R6=7, R7=0, R8=4, R9=1
//   R10=0 (flushed), R11=0 (flushed), R15=0 (flushed)
//   R16=1, R20=0, R21=25

MOVI R1 10
MOVI R2 5
ADD  R3 R1
SUB  R3 R2
MUL  R3 R2
ANDI R3 15
MOVI R4 9
EOR  R3 R4
SLC  R1 2
SRC  R1 2
MOVI R5 7
STR  R5 0
LDR  R6 0
MOVI R7 0
BEQZ R7 2
MOVI R10 99
MOVI R11 88
MOVI R8 3
MOVI R9 1
BEQZ R8 1
ADD  R8 R9
MOVI R20 0
MOVI R21 25
BR   R20 R21
MOVI R15 55
MOVI R16 0
ADD  R16 R9