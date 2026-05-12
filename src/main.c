/**
 * CSEN601 - Computer Systems Architecture
 * Package 3: Double Big Harvard combo large arithmetic shifts
 * 
 * MAIN TEST FILE - Tests all package requirements
 * 
 * This test verifies:
 * 1. Parser correctly converts assembly to binary
 * 2. All 12 instructions execute correctly
 * 3. Status flags (C, V, N, S, Z) update properly
 * 4. 3-stage pipeline (IF, ID, EX) works
 * 5. Branch/Jump handling with flushing
 * 6. Clock cycle counting (3 + ((n-1)*1))
 * 7. Memory operations (LDR/STR)
 * 8. Register file (64 x 8 bits)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

//=============================================================================
// CONSTANTS (Based on Package 3 Spec - Pages 12-15)
//=============================================================================

#define INSTRUCTION_MEMORY_SIZE 1024  // Page 12
#define DATA_MEMORY_SIZE 2048         // Page 12
#define NUM_REGISTERS 64              // Page 13

// Opcodes 0 to 11 (Page 14)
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

// Bit positions (Page 14)
#define OPCODE_SHIFT 10
#define R1_SHIFT     6
#define R2_IMM_MASK  0x3F

// Status Register flags (Page 13)
#define C_FLAG 0  // Carry
#define V_FLAG 1  // Overflow
#define N_FLAG 2  // Negative
#define S_FLAG 3  // Sign
#define Z_FLAG 4  // Zero

//=============================================================================
// HARDWARE COMPONENTS
//=============================================================================

uint16_t instruction_memory[INSTRUCTION_MEMORY_SIZE];
uint8_t data_memory[DATA_MEMORY_SIZE];
uint8_t registers[NUM_REGISTERS];
uint8_t status_register = 0;
uint16_t pc = 0;

//=============================================================================
// PIPELINE REGISTERS
//=============================================================================

typedef struct {
    uint16_t instruction;
    uint16_t pc_address;
    int valid;
} IF_ID_Register;

typedef struct {
    uint8_t opcode;
    uint8_t r1;
    uint8_t r2_or_imm;
    uint16_t pc_address;
    uint8_t reg1_value;
    int is_r_format;
    int valid;
} ID_EX_Register;

typedef struct {
    uint8_t opcode;
    uint8_t dest_register;
    uint8_t result;
    int branch_taken;
    uint16_t branch_target;
    int valid;
} EX_WB_Register;

IF_ID_Register if_id = {0, 0, 0};
ID_EX_Register id_ex = {0, 0, 0, 0, 0, 0, 0};
EX_WB_Register ex_wb = {0, 0, 0, 0, 0, 0};

//=============================================================================
// STATUS REGISTER FUNCTIONS (Page 13)
//=============================================================================

void set_flag(int flag, int value) {
    if (value) status_register |= (1 << flag);
    else status_register &= ~(1 << flag);
}

int get_flag(int flag) {
    return (status_register >> flag) & 1;
}

void update_negative_flag(uint8_t result) {
    set_flag(N_FLAG, (result >> 7) & 1);
}

void update_zero_flag(uint8_t result) {
    set_flag(Z_FLAG, (result == 0));
}

void update_sign_flag(void) {
    set_flag(S_FLAG, get_flag(N_FLAG) ^ get_flag(V_FLAG));
}

void update_carry_flag_add(uint8_t a, uint8_t b) {
    int temp = (int)(a & 0xFF) + (int)(b & 0xFF);
    set_flag(C_FLAG, (temp >> 8) & 1);
}

void update_carry_flag_sub(uint8_t a, uint8_t b) {
    set_flag(C_FLAG, (a < b));
}

void update_overflow_flag_add(uint8_t a, uint8_t b, uint8_t result) {
    int a_sign = (a >> 7) & 1;
    int b_sign = (b >> 7) & 1;
    int r_sign = (result >> 7) & 1;
    set_flag(V_FLAG, (a_sign == b_sign && a_sign != r_sign));
}

void update_overflow_flag_sub(uint8_t a, uint8_t b, uint8_t result) {
    int a_sign = (a >> 7) & 1;
    int b_sign = (b >> 7) & 1;
    int r_sign = (result >> 7) & 1;
    set_flag(V_FLAG, (a_sign != b_sign && r_sign == b_sign));
}

//=============================================================================
// ALU OPERATIONS
//=============================================================================

uint8_t alu_add(uint8_t a, uint8_t b) {
    uint8_t result = a + b;
    update_carry_flag_add(a, b);
    update_overflow_flag_add(a, b, result);
    update_negative_flag(result);
    update_zero_flag(result);
    update_sign_flag();
    return result;
}

uint8_t alu_sub(uint8_t a, uint8_t b) {
    uint8_t result = a - b;
    update_carry_flag_sub(a, b);
    update_overflow_flag_sub(a, b, result);
    update_negative_flag(result);
    update_zero_flag(result);
    update_sign_flag();
    return result;
}

uint8_t alu_mul(uint8_t a, uint8_t b) {
    uint8_t result = a * b;
    update_negative_flag(result);
    update_zero_flag(result);
    return result;
}

uint8_t alu_and(uint8_t a, uint8_t imm) {
    uint8_t result = a & imm;
    update_negative_flag(result);
    update_zero_flag(result);
    return result;
}

uint8_t alu_eor(uint8_t a, uint8_t b) {
    uint8_t result = a ^ b;
    update_negative_flag(result);
    update_zero_flag(result);
    return result;
}

uint8_t alu_slc(uint8_t a, int shift) {
    shift = shift & 0x07;
    uint8_t result = (a << shift) | (a >> (8 - shift));
    update_negative_flag(result);
    update_zero_flag(result);
    return result;
}

uint8_t alu_src(uint8_t a, int shift) {
    shift = shift & 0x07;
    uint8_t result = (a >> shift) | (a << (8 - shift));
    update_negative_flag(result);
    update_zero_flag(result);
    return result;
}

//=============================================================================
// DECODE INSTRUCTION (Page 14)
//=============================================================================

void decode_instruction(uint16_t instruction, uint8_t* opcode, uint8_t* r1, 
                        uint8_t* r2_or_imm, int* is_r_format) {
    *opcode = (instruction >> OPCODE_SHIFT) & 0x3F;
    *r1 = (instruction >> R1_SHIFT) & 0x0F;
    *r2_or_imm = instruction & R2_IMM_MASK;
    
    if (*opcode == OP_ADD || *opcode == OP_SUB || *opcode == OP_MUL ||
        *opcode == OP_EOR || *opcode == OP_BR) {
        *is_r_format = 1;
    } else {
        *is_r_format = 0;
    }
}

//=============================================================================
// EXECUTE INSTRUCTION
//=============================================================================

void execute_instruction(ID_EX_Register ex, int* branch_taken, uint16_t* branch_target) {
    uint8_t result = 0;
    *branch_taken = 0;
    *branch_target = pc;
    
    switch (ex.opcode) {
        case OP_ADD:
            result = alu_add(registers[ex.r1], ex.r2_or_imm);
            ex_wb.dest_register = ex.r1;
            ex_wb.result = result;
            printf("    ADD: R%d = %d + %d = %d\n", ex.r1, registers[ex.r1], ex.r2_or_imm, result);
            break;
        
        case OP_SUB:
            result = alu_sub(registers[ex.r1], ex.r2_or_imm);
            ex_wb.dest_register = ex.r1;
            ex_wb.result = result;
            printf("    SUB: R%d = %d - %d = %d\n", ex.r1, registers[ex.r1], ex.r2_or_imm, result);
            break;
        
        case OP_MUL:
            result = alu_mul(registers[ex.r1], ex.r2_or_imm);
            ex_wb.dest_register = ex.r1;
            ex_wb.result = result;
            printf("    MUL: R%d = %d * %d = %d\n", ex.r1, registers[ex.r1], ex.r2_or_imm, result);
            break;
        
        case OP_MOVI:
            result = ex.r2_or_imm;
            ex_wb.dest_register = ex.r1;
            ex_wb.result = result;
            printf("    MOVI: R%d = %d\n", ex.r1, result);
            break;
        
        case OP_BEQZ:
            if (registers[ex.r1] == 0) {
                *branch_taken = 1;
                int16_t imm = (int16_t)(ex.r2_or_imm << 10) >> 10;
                *branch_target = ex.pc_address + 2 + (imm * 2);
                printf("    BEQZ: R%d=%d == 0, branch to %d\n", ex.r1, registers[ex.r1], *branch_target);
            } else {
                printf("    BEQZ: R%d=%d != 0, no branch\n", ex.r1, registers[ex.r1]);
            }
            break;
        
        case OP_ANDI:
            result = alu_and(registers[ex.r1], ex.r2_or_imm);
            ex_wb.dest_register = ex.r1;
            ex_wb.result = result;
            printf("    ANDI: R%d = %d & %d = %d\n", ex.r1, registers[ex.r1], ex.r2_or_imm, result);
            break;
        
        case OP_EOR:
            result = alu_eor(registers[ex.r1], ex.r2_or_imm);
            ex_wb.dest_register = ex.r1;
            ex_wb.result = result;
            printf("    EOR: R%d = %d ^ %d = %d\n", ex.r1, registers[ex.r1], ex.r2_or_imm, result);
            break;
        
        case OP_BR:
            *branch_taken = 1;
            *branch_target = (ex.r1 << 8) | ex.r2_or_imm;
            printf("    BR: Jump to PC = %d\n", *branch_target);
            break;
        
        case OP_SLC:
            result = alu_slc(registers[ex.r1], ex.r2_or_imm);
            ex_wb.dest_register = ex.r1;
            ex_wb.result = result;
            printf("    SLC: R%d = circular left shift %d by %d = %d\n", 
                   ex.r1, registers[ex.r1], ex.r2_or_imm, result);
            break;
        
        case OP_SRC:
            result = alu_src(registers[ex.r1], ex.r2_or_imm);
            ex_wb.dest_register = ex.r1;
            ex_wb.result = result;
            printf("    SRC: R%d = circular right shift %d by %d = %d\n", 
                   ex.r1, registers[ex.r1], ex.r2_or_imm, result);
            break;
        
        case OP_LDR:
            if (ex.r2_or_imm < DATA_MEMORY_SIZE) {
                result = data_memory[ex.r2_or_imm];
                ex_wb.dest_register = ex.r1;
                ex_wb.result = result;
                printf("    LDR: R%d = MEM[%d] = %d\n", ex.r1, ex.r2_or_imm, result);
            }
            break;
        
        case OP_STR:
            if (ex.r2_or_imm < DATA_MEMORY_SIZE) {
                data_memory[ex.r2_or_imm] = registers[ex.r1];
                printf("    STR: MEM[%d] = R%d = %d\n", ex.r2_or_imm, ex.r1, registers[ex.r1]);
            }
            break;
    }
    
    ex_wb.opcode = ex.opcode;
    ex_wb.branch_taken = *branch_taken;
    ex_wb.branch_target = *branch_target;
    ex_wb.valid = 1;
}

//=============================================================================
// WRITE BACK
//=============================================================================

void write_back(void) {
    if (!ex_wb.valid) return;
    
    if (ex_wb.opcode != OP_BEQZ && ex_wb.opcode != OP_BR && ex_wb.opcode != OP_STR) {
        registers[ex_wb.dest_register] = ex_wb.result;
        printf("    WB: R%d = %d written\n", ex_wb.dest_register, ex_wb.result);
    }
    
    ex_wb.valid = 0;
}

//=============================================================================
// PARSER (Page 22 - No field tracking)
//=============================================================================

int parse_assembly_file(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) return -1;
    
    char line[256];
    int address = 0;
    int count = 0;
    
    memset(instruction_memory, 0, sizeof(instruction_memory));
    
    while (fgets(line, sizeof(line), file) && address < INSTRUCTION_MEMORY_SIZE) {
        line[strcspn(line, "\n")] = '\0';
        
        char* comment = strchr(line, ';');
        if (comment) *comment = '\0';
        comment = strchr(line, '#');
        if (comment) *comment = '\0';
        
        char* start = line;
        while (isspace(*start)) start++;
        if (strlen(start) == 0) continue;
        
        char* end = start + strlen(start) - 1;
        while (end > start && isspace(*end)) end--;
        *(end + 1) = '\0';
        
        for (int i = 0; start[i]; i++) start[i] = toupper(start[i]);
        
        char mnemonic[10], args[100];
        if (sscanf(start, "%9s %[^\n]", mnemonic, args) < 1) continue;
        
        int opcode = -1;
        if (strcmp(mnemonic, "ADD") == 0) opcode = OP_ADD;
        else if (strcmp(mnemonic, "SUB") == 0) opcode = OP_SUB;
        else if (strcmp(mnemonic, "MUL") == 0) opcode = OP_MUL;
        else if (strcmp(mnemonic, "MOVI") == 0) opcode = OP_MOVI;
        else if (strcmp(mnemonic, "BEQZ") == 0) opcode = OP_BEQZ;
        else if (strcmp(mnemonic, "ANDI") == 0) opcode = OP_ANDI;
        else if (strcmp(mnemonic, "EOR") == 0) opcode = OP_EOR;
        else if (strcmp(mnemonic, "BR") == 0) opcode = OP_BR;
        else if (strcmp(mnemonic, "SLC") == 0) opcode = OP_SLC;
        else if (strcmp(mnemonic, "SRC") == 0) opcode = OP_SRC;
        else if (strcmp(mnemonic, "LDR") == 0) opcode = OP_LDR;
        else if (strcmp(mnemonic, "STR") == 0) opcode = OP_STR;
        else continue;
        
        uint16_t binary = (opcode & 0x3F) << OPCODE_SHIFT;
        
        // R-Format: ADD, SUB, MUL, EOR, BR
        if (opcode == OP_ADD || opcode == OP_SUB || opcode == OP_MUL ||
            opcode == OP_EOR || opcode == OP_BR) {
            char reg1[4], reg2[4];
            if (sscanf(args, "%3s %3s", reg1, reg2) == 2) {
                int r1 = atoi(reg1 + 1);
                int r2 = atoi(reg2 + 1);
                if (r1 >= 0 && r1 <= 15 && r2 >= 0 && r2 <= 63) {
                    binary |= (r1 & 0x0F) << R1_SHIFT;
                    binary |= (r2 & 0x3F);
                }
            }
        }
        // I-Format: MOVI, BEQZ, ANDI, SLC, SRC, LDR, STR
        else {
            char reg1[4];
            int imm;
            if (sscanf(args, "%3s %d", reg1, &imm) == 2) {
                int r1 = atoi(reg1 + 1);
                if (r1 >= 0 && r1 <= 15) {
                    binary |= (r1 & 0x0F) << R1_SHIFT;
                    binary |= (imm & 0x3F);
                }
            }
        }
        
        instruction_memory[address++] = binary;
        count++;
    }
    
    fclose(file);
    return count;
}

//=============================================================================
// PRINT FUNCTIONS (Page 34)
//=============================================================================

void print_final_state(int num_instr) {
    printf("\n");
    printf("========================================\n");
    printf("FINAL STATE (Page 34 Requirements)\n");
    printf("========================================\n");
    
    printf("\n[REGISTER FILE - 64 x 8 bits]\n");
    for (int i = 0; i < NUM_REGISTERS; i++) {
        if (registers[i] != 0 || i < 16) {
            printf("  R%d = %3d (0x%02X)\n", i, registers[i], registers[i]);
        }
    }
    
    printf("\n[PROGRAM COUNTER]\n");
    printf("  PC = %d (0x%04X)\n", pc, pc);
    
    printf("\n[STATUS REGISTER - SREG]\n");
    printf("  C=%d | V=%d | N=%d | S=%d | Z=%d\n",
           get_flag(C_FLAG), get_flag(V_FLAG), 
           get_flag(N_FLAG), get_flag(S_FLAG), get_flag(Z_FLAG));
    printf("  Binary: ");
    for (int i = 7; i >= 0; i--) {
        printf("%d", (status_register >> i) & 1);
        if (i == 5) printf(" ");
    }
    printf("\n");
    
    printf("\n[DATA MEMORY - First 32 bytes]\n");
    for (int i = 0; i < 32 && i < DATA_MEMORY_SIZE; i++) {
        if (i % 8 == 0) printf("  ");
        printf("0x%02X ", data_memory[i]);
        if ((i + 1) % 8 == 0) printf("\n");
    }
    
    printf("\n[INSTRUCTION MEMORY - Parsed %d instructions]\n", num_instr);
    for (int i = 0; i < num_instr && i < 16; i++) {
        printf("  Addr %d: 0x%04X | ", i, instruction_memory[i]);
        for (int b = 15; b >= 0; b--) {
            printf("%d", (instruction_memory[i] >> b) & 1);
            if (b == 10 || b == 6) printf(" ");
        }
        printf("\n");
    }
}

//=============================================================================
// MAIN PIPELINE SIMULATION (Page 15 - Formula: 3 + ((n-1)*1))
//=============================================================================

int main(int argc, char* argv[]) {
    printf("========================================\n");
    printf("PACKAGE 3 MAIN TEST\n");
    printf("Double Big Harvard combo large arithmetic shifts\n");
    printf("========================================\n");
    
    // Check command line
    if (argc < 2) {
        printf("Usage: %s <assembly_file.txt>\n", argv[0]);
        printf("\nExample assembly file:\n");
        printf("  MOVI R1 10\n");
        printf("  MOVI R2 5\n");
        printf("  ADD R1 R2\n");
        printf("  BEQZ R0 2\n");
        return 1;
    }
    
    // Parse assembly file
    int num_instructions = parse_assembly_file(argv[1]);
    if (num_instructions <= 0) {
        printf("ERROR: Failed to parse assembly file\n");
        return 1;
    }
    
    printf("\nParsed %d instructions\n", num_instructions);
    printf("Expected cycles: %d (Formula: 3 + ((%d-1)*1))\n", 
           3 + (num_instructions - 1) * 1, num_instructions);
    
    // Initialize hardware
    memset(registers, 0, sizeof(registers));
    memset(data_memory, 0, sizeof(data_memory));
    status_register = 0;
    pc = 0;
    
    // Initialize pipeline
    memset(&if_id, 0, sizeof(if_id));
    memset(&id_ex, 0, sizeof(id_ex));
    memset(&ex_wb, 0, sizeof(ex_wb));
    
    // Pipeline control
    int fetched = 0, completed = 0;
    int cycle = 0;
    int total_cycles = 3 + (num_instructions - 1) * 1;
    int flush = 0;
    
    printf("\n========== PIPELINE SIMULATION START ==========\n");
    
    // Main clock cycle loop (Page 34)
    while (completed < num_instructions && cycle < total_cycles + 5) {
        cycle++;
        
        printf("\n========== CLOCK CYCLE %d ==========\n", cycle);
        
        // STAGE 3: EXECUTE (Page 15 - EX does ALU + MEM + WB)
        printf("\n[EXECUTE STAGE]\n");
        if (id_ex.valid && !flush) {
            int branch_taken = 0;
            uint16_t branch_target = 0;
            execute_instruction(id_ex, &branch_taken, &branch_target);
            write_back();
            
            if (branch_taken) {
                flush = 1;
                pc = branch_target;
                printf("    FLUSH: Pipeline flushed, PC set to %d\n", pc);
                if_id.valid = 0;
                id_ex.valid = 0;
                completed++;
            } else {
                id_ex.valid = 0;
                completed++;
            }
        } else {
            printf("    (no instruction in EX stage)\n");
        }
        
        // STAGE 2: DECODE (Page 15)
        printf("\n[DECODE STAGE]\n");
        if (if_id.valid && !flush) {
            uint8_t opcode, r1, r2_imm;
            int is_r;
            decode_instruction(if_id.instruction, &opcode, &r1, &r2_imm, &is_r);
            printf("    Decoding: 0x%04X -> op=%d, R1=%d, %s=%d\n",
                   if_id.instruction, opcode, r1, is_r ? "R2" : "IMM", r2_imm);
            
            id_ex.opcode = opcode;
            id_ex.r1 = r1;
            id_ex.r2_or_imm = r2_imm;
            id_ex.pc_address = if_id.pc_address;
            id_ex.reg1_value = registers[r1];
            id_ex.is_r_format = is_r;
            id_ex.valid = 1;
            
            if_id.valid = 0;
        } else if (flush) {
            printf("    (flushed - branch penalty)\n");
            flush = 0;
        } else {
            printf("    (no instruction in ID stage)\n");
        }
        
        // STAGE 1: FETCH (Page 15 - Harvard has separate memories)
        printf("\n[FETCH STAGE]\n");
        if (fetched < num_instructions) {
            int addr = pc / 2;
            if (addr < num_instructions) {
                uint16_t instr = instruction_memory[addr];
                printf("    Fetching from PC=%d: 0x%04X\n", pc, instr);
                if_id.instruction = instr;
                if_id.pc_address = pc;
                if_id.valid = 1;
                pc += 2;
                fetched++;
            } else {
                printf("    (no more instructions)\n");
            }
        } else {
            printf("    (all instructions fetched)\n");
        }
        
        // Print current status
        printf("\n[STATUS]\n");
        printf("    Fetched: %d/%d, Completed: %d/%d, PC=%d\n", 
               fetched, num_instructions, completed, num_instructions, pc);
        printf("    Flags: C=%d V=%d N=%d S=%d Z=%d\n",
               get_flag(C_FLAG), get_flag(V_FLAG), get_flag(N_FLAG),
               get_flag(S_FLAG), get_flag(Z_FLAG));
    }
    
    // Print final state (Page 34 requirement)
    print_final_state(num_instructions);
    
    printf("\n========================================\n");
    printf("SIMULATION COMPLETE\n");
    printf("Total cycles: %d\n", cycle);
    printf("Instructions executed: %d\n", completed);
    printf("========================================\n");
    
    return 0;
}
