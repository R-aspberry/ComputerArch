#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "../hardware/memory.h"
#include "../hardware/registerFile.h"
#include "../utils/parser.h"
#include "alu.h"

// TODO: Replace with real function when teammate finishes
extern void decode_instruction(void);
extern int opcode;
extern int R1;
extern int R2;
extern int immediate;

extern uint16_t instruction_memory[INSTRUCTION_MEMORY_SIZE];

typedef struct {
    bool valid;
    uint16_t raw;
    uint16_t pc;
    uint8_t opcode;
    uint8_t r1;
    uint8_t r2;
    int8_t imm;
    uint8_t op1;
    uint8_t op2;
    uint8_t result;
} PipelineSlot;

static PipelineSlot stage_IF;
static PipelineSlot stage_ID;
static PipelineSlot stage_EX;
static uint16_t program_length = 0;
static unsigned cycle = 1;

static int8_t sign_extend_6(uint8_t value) {
    value &= 0x3F;
    if (value & 0x20) {
        return (int8_t)(value | 0xC0);
    }
    return (int8_t)value;
}

static const char* opcode_name(uint8_t op) {
    switch (op) {
        case OP_ADD:  return "ADD";
        case OP_SUB:  return "SUB";
        case OP_MUL:  return "MUL";
        case OP_MOVI: return "MOVI";
        case OP_BEQZ: return "BEQZ";
        case OP_ANDI: return "ANDI";
        case OP_EOR:  return "EOR";
        case OP_BR:   return "BR";
        case OP_SLC:  return "SLC";
        case OP_SRC:  return "SRC";
        case OP_LDR:  return "LDR";
        case OP_STR:  return "STR";
        default:      return "NOP";
    }
}

static void clear_slot(PipelineSlot* slot) {
    memset(slot, 0, sizeof(*slot));
}

static void load_program_into_memory(const char* filename) {
    // TODO: Replace with real function when teammate finishes
    int parsed = parse_assembly_file(filename);
    if (parsed < 0) {
        program_length = 0;
        return;
    }

    program_length = (uint16_t)parsed;
    for (uint16_t i = 0; i < program_length; i++) {
        write_instruction(i, instruction_memory[i]);
    }
}

static void decode_slot_from_pc(PipelineSlot* slot) {
    uint16_t saved_pc = rf->PC;

    set_pc(slot->pc);
    decode_instruction();

    slot->valid = true;
    slot->opcode = (uint8_t)opcode;
    slot->r1 = (uint8_t)R1;
    slot->r2 = (uint8_t)R2;
    slot->imm = sign_extend_6((uint8_t)immediate);
    slot->op1 = read_gprs(slot->r1);
    slot->op2 = read_gprs(slot->r2);

    set_pc(saved_pc);
}

static void update_flags_from_result(uint8_t result, bool carry, bool overflow) {
    update_c(carry ? 1 : 0);
    update_v(overflow ? 1 : 0);
    update_n((result & 0x80) != 0);
    update_s((((result & 0x80) != 0) ^ overflow) ? 1 : 0);
    update_z(result == 0);
}

static bool execute_slot(PipelineSlot* slot, uint16_t* branch_target) {
    bool branch_taken = false;
    bool carry = false;
    bool overflow = false;

    if (!slot->valid) {
        return false;
    }

    // TODO: Replace with real function when teammate finishes
    switch (slot->opcode) {
        case OP_ADD: {
            unsigned sum = (unsigned)slot->op1 + (unsigned)slot->op2;
            slot->result = (uint8_t)sum;
            carry = sum > 0xFF;
            overflow = ((~(slot->op1 ^ slot->op2) & (slot->op1 ^ slot->result)) & 0x80) != 0;
            write_gprs(slot->r1, slot->result);
            update_flags_from_result(slot->result, carry, overflow);
            break;
        }
        case OP_SUB: {
            int diff = (int)slot->op1 - (int)slot->op2;
            slot->result = (uint8_t)diff;
            carry = slot->op1 < slot->op2;
            overflow = (((slot->op1 ^ slot->op2) & (slot->op1 ^ slot->result)) & 0x80) != 0;
            write_gprs(slot->r1, slot->result);
            update_flags_from_result(slot->result, carry, overflow);
            break;
        }
        case OP_MUL: {
            unsigned product = (unsigned)slot->op1 * (unsigned)slot->op2;
            slot->result = (uint8_t)product;
            carry = product > 0xFF;
            overflow = carry;
            write_gprs(slot->r1, slot->result);
            update_flags_from_result(slot->result, carry, overflow);
            break;
        }
        case OP_MOVI: {
            slot->result = (uint8_t)slot->imm;
            write_gprs(slot->r1, slot->result);
            update_flags_from_result(slot->result, false, false);
            break;
        }
        case OP_ANDI: {
            slot->result = (uint8_t)and(slot->op1, (int)(slot->imm & 0x3F));
            write_gprs(slot->r1, slot->result);
            update_flags_from_result(slot->result, false, false);
            break;
        }
        case OP_EOR: {
            slot->result = (uint8_t)eor(slot->op1, slot->op2);
            write_gprs(slot->r1, slot->result);
            update_flags_from_result(slot->result, false, false);
            break;
        }
        case OP_SLC: {
            unsigned shift = (unsigned)slot->imm & 0x07;
            slot->result = (shift == 0) ? slot->op1 : (uint8_t)shl_circ(slot->op1, (int)shift);
            write_gprs(slot->r1, slot->result);
            update_flags_from_result(slot->result, false, false);
            break;
        }
        case OP_SRC: {
            unsigned shift = (unsigned)slot->imm & 0x07;
            slot->result = (shift == 0) ? slot->op1 : (uint8_t)shr_circ(slot->op1, (int)shift);
            write_gprs(slot->r1, slot->result);
            update_flags_from_result(slot->result, false, false);
            break;
        }
        case OP_LDR: {
            uint16_t address = (uint16_t)(slot->imm & 0x3F);
            slot->result = read_data(address);
            write_gprs(slot->r1, slot->result);
            update_flags_from_result(slot->result, false, false);
            break;
        }
        case OP_STR: {
            uint16_t address = (uint16_t)(slot->imm & 0x3F);
            write_data(address, slot->op1);
            break;
        }
        case OP_BEQZ: {
            if (slot->op1 == 0) {
                *branch_target = (uint16_t)(slot->pc + 1 + slot->imm);
                branch_taken = true;
            }
            break;
        }
        case OP_BR: {
            *branch_target = (uint16_t)(slot->pc + 1 + slot->imm);
            branch_taken = true;
            break;
        }
        default:
            break;
    }

    return branch_taken;
}

static void print_slot(const char* label, const PipelineSlot* slot) {
    if (!slot->valid) {
        printf("%s: empty\n", label);
        return;
    }

    printf("%s: PC=%u RAW=0x%04X %-5s R1=R%u R2=R%u IMM=%d",
           label,
           slot->pc,
           slot->raw,
           opcode_name(slot->opcode),
           slot->r1,
           slot->r2,
           slot->imm);

    if (strcmp(label, "EX") == 0) {
        printf(" RESULT=0x%02X", slot->result);
    }

    printf("\n");
}

static bool pipeline_empty(void) {
    return !stage_IF.valid && !stage_ID.valid && !stage_EX.valid;
}

void run_processor(void) {
    clear_slot(&stage_IF);
    clear_slot(&stage_ID);
    clear_slot(&stage_EX);

    if (mem == NULL) {
        init_memory();
    }
    if (rf == NULL) {
        init_register_file();
    }
    set_pc(0);

    load_program_into_memory("program.txt");

    if (program_length == 0) {
        printf("No instructions loaded.\n");
        return;
    }

    stage_IF.valid = true;
    stage_IF.pc = 0;
    stage_IF.raw = read_instruction(0);
    set_pc(1);

    while (1) {
        PipelineSlot next_IF;
        PipelineSlot next_ID;
        PipelineSlot next_EX;
        bool branch_taken = false;
        uint16_t branch_target = 0;
        uint16_t fetch_pc = rf->PC;

        clear_slot(&next_IF);
        clear_slot(&next_ID);
        clear_slot(&next_EX);

        printf("Clock Cycle: %u\n", cycle);

        if (stage_EX.valid) {
            branch_taken = execute_slot(&stage_EX, &branch_target);
        }

        if (branch_taken) {
            set_pc(branch_target);
            clear_slot(&next_IF);
            clear_slot(&next_ID);
            clear_slot(&next_EX);
            printf("Branch taken to PC=%u, pipeline flushed.\n", branch_target);
        } else {
            if (stage_IF.valid) {
                next_ID = stage_IF;
                decode_slot_from_pc(&next_ID);
                printf("ID: %s decoded at PC %u\n", opcode_name(next_ID.opcode), next_ID.pc);
            }

            if (fetch_pc < program_length) {
                next_IF.valid = true;
                next_IF.pc = fetch_pc;
                next_IF.raw = read_instruction(fetch_pc);
                set_pc(fetch_pc + 1);
                printf("IF: fetched PC %u\n", next_IF.pc);
            }

            next_EX = stage_ID;
        }

        print_slot("IF", &stage_IF);
        print_slot("ID", &stage_ID);
        print_slot("EX", &stage_EX);
        printf("SREG: 0x%02X  PC: %u\n", rf->SREG, rf->PC);

        stage_IF = next_IF;
        stage_ID = next_ID;
        stage_EX = next_EX;

        cycle++;

        if (rf->PC >= program_length && pipeline_empty()) {
            break;
        }
    }
}
