#include <stdio.h>
#include <stdint.h>

// Shared Struct Definition (Must match decoder.c exactly)
typedef struct {
    int valid;
    uint16_t raw;
    uint16_t pc;
    uint8_t opcode;
    uint8_t r1, r2;
    int8_t imm;
    int8_t val1, val2, result;
} Instruction;

// Extern declarations (No .h files used)
extern void decode_instruction(Instruction* instr);
extern int8_t alu_add(int8_t a, int8_t b); // Assume these are in alu.c
extern uint16_t read_instruction(uint16_t address);
extern void write_gp_register(int index, int8_t value);
extern uint16_t PC; // Program Counter from your hardware file
extern int total_instructions;

// Pipeline Latches
Instruction stage_IF, stage_ID, stage_EX;
int cycle = 1;

void run_processor() {
    while (1) {
        printf("Clock Cycle: %d\n", cycle); [cite: 693]

        // --- 1. EXECUTE STAGE --- [cite: 268-271]
        if (stage_EX.valid) {
            // Call ALU functions here based on opcode
            // Example: if (stage_EX.opcode == 0) stage_EX.result = alu_add(...)
            // Write result back to register file
            if (stage_EX.opcode != 11 && stage_EX.opcode != 4) { // Not STR or BEQZ
                write_gp_register(stage_EX.r1, stage_EX.result);
            }
            printf("EX: Opcode %d processed\n", stage_EX.opcode);
        }

        // --- 2. DECODE STAGE --- [cite: 267]
        if (stage_ID.valid) {
            decode_instruction(&stage_ID);
            printf("ID: Instruction at PC %d decoded\n", stage_ID.pc);
        }

        // --- 3. FETCH STAGE --- [cite: 266]
        if (PC < total_instructions) {
            stage_IF.raw = read_instruction(PC);
            stage_IF.pc = PC;
            stage_IF.valid = 1;
            PC++;
            printf("IF: Fetched PC %d\n", stage_IF.pc);
        } else {
            stage_IF.valid = 0;
        }

        // Check if finished [cite: 417]
        if (!stage_IF.valid && !stage_ID.valid && !stage_EX.valid) break;

        // Advance Pipeline (Shift Latches)
        stage_EX = stage_ID;
        stage_ID = stage_IF;

        cycle++;
    }
}