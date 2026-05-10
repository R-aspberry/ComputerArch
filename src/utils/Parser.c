// File reader & bit-concatenator
// ...implementation details...
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

#define INSTRUCTION_MEMORY_SIZE 1024

// Opcodes from 0 to 11 as per Page 14 of project description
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

#define OPCODE_SHIFT 12  //raghad i chnaged this from 10 to 12 because 4 bits for opcode
#define R1_SHIFT     6

uint16_t instruction_memory[INSTRUCTION_MEMORY_SIZE];

int get_opcode(const char* mnemonic) {
    if (strcmp(mnemonic, "ADD") == 0) return OP_ADD;
    if (strcmp(mnemonic, "SUB") == 0) return OP_SUB;
    if (strcmp(mnemonic, "MUL") == 0) return OP_MUL;
    if (strcmp(mnemonic, "MOVI") == 0) return OP_MOVI;
    if (strcmp(mnemonic, "BEQZ") == 0) return OP_BEQZ;
    if (strcmp(mnemonic, "ANDI") == 0) return OP_ANDI;
    if (strcmp(mnemonic, "EOR") == 0) return OP_EOR;
    if (strcmp(mnemonic, "BR") == 0) return OP_BR;
    if (strcmp(mnemonic, "SLC") == 0) return OP_SLC;
    if (strcmp(mnemonic, "SRC") == 0) return OP_SRC;
    if (strcmp(mnemonic, "LDR") == 0) return OP_LDR;
    if (strcmp(mnemonic, "STR") == 0) return OP_STR;
    return -1;
}

int get_register_number(const char* reg_str) {
    if (reg_str[0] != 'R' && reg_str[0] != 'r') return -1;
    return atoi(reg_str + 1);
}

void trim_whitespace(char* str) {
    char* start = str;
    char* end;
    while(isspace((unsigned char)*start)) start++;
    if(*start == 0) {
        str[0] = '\0';
        return;
    }
    end = start + strlen(start) - 1;
    while(end > start && isspace((unsigned char)*end)) end--;
    memmove(str, start, end - start + 1);
    str[end - start + 1] = '\0';
}

void remove_comments(char* line) {
    char* comment;
    comment = strstr(line, "//");
    if (comment) *comment = '\0';
    comment = strchr(line, ';');
    if (comment) *comment = '\0';
    comment = strchr(line, '#');
    if (comment) *comment = '\0';
}

void normalize_separators(char* str) {
    for (char* p = str; *p; p++) {
        if (*p == ',' || *p == '\t') {
            *p = ' ';
        }
    }
}

int parse_assembly_file(const char* filename) {
    FILE* file;
    char line[256];
    int address = 0;
    int parsed_count = 0;
    
    memset(instruction_memory, 0, sizeof(instruction_memory));
    
    file = fopen(filename, "r");
    if (file == NULL) {
        printf("ERROR: Cannot open file '%s'\n", filename);
        return -1;
    }
    
    while (fgets(line, sizeof(line), file) != NULL && address < INSTRUCTION_MEMORY_SIZE) {
        line[strcspn(line, "\n")] = '\0';
        remove_comments(line);
        trim_whitespace(line);
        
        if (strlen(line) == 0) {
            continue;
        }
        
        for (int i = 0; line[i]; i++) {
            line[i] = toupper(line[i]);
        }
        
        char mnemonic[10];
        char args[100];
        
        if (sscanf(line, "%9s %[^\n]", mnemonic, args) < 1) {
            continue;
        }
        
        int opcode = get_opcode(mnemonic);
        if (opcode == -1) {
            printf("WARNING: Unknown instruction '%s' at address %d\n", mnemonic, address);
            continue;
        }
        
        uint16_t binary_instruction = 0;
        binary_instruction |= (opcode & 0x3F) << OPCODE_SHIFT;
        
        // R-Format: ADD, SUB, MUL, EOR, BR
        if (opcode == OP_ADD || opcode == OP_SUB || opcode == OP_MUL || 
            opcode == OP_EOR || opcode == OP_BR) {
            
            char reg1[4], reg2[4];
            int r1, r2;
            
            if (sscanf(args, "%3s %3s", reg1, reg2) != 2) {
                printf("WARNING: Invalid R-format instruction at address %d\n", address);
                continue;
            }
            
            r1 = get_register_number(reg1);
            r2 = get_register_number(reg2);
            
            if (r1 < 0 || r1 > 15) {
                printf("WARNING: Invalid R1 register %s (must be R0-R15) at address %d\n", reg1, address);
                continue;
            }
            if (r2 < 0 || r2 > 63) {
                printf("WARNING: Invalid R2 register %s (must be R0-R63) at address %d\n", reg2, address);
                continue;
            }
            
            binary_instruction |= (r1 & 0x0F) << R1_SHIFT;
            binary_instruction |= (r2 & 0x3F);
        }
        // I-Format: MOVI, BEQZ, ANDI, SLC, SRC
        else if (opcode == OP_MOVI || opcode == OP_BEQZ || opcode == OP_ANDI || 
                 opcode == OP_SLC || opcode == OP_SRC) {
            
            char reg1[4];
            int imm;
            int r1;
            
            if (sscanf(args, "%3s %d", reg1, &imm) != 2) {
                printf("WARNING: Invalid I-format instruction at address %d\n", address);
                continue;
            }
            
            r1 = get_register_number(reg1);
            
            if (r1 < 0 || r1 > 15) {
                printf("WARNING: Invalid R1 register %s (must be R0-R15) at address %d\n", reg1, address);
                continue;
            }
            
            int imm6 = imm & 0x3F;
            
            binary_instruction |= (r1 & 0x0F) << R1_SHIFT;
            binary_instruction |= (imm6 & 0x3F);
        }
        // LDR and STR
        else if (opcode == OP_LDR || opcode == OP_STR) {
            char reg1[4];
            int addr;
            int r1;
            
            if (sscanf(args, "%3s %d", reg1, &addr) != 2) {
                printf("WARNING: Invalid LDR/STR instruction at address %d\n", address);
                continue;
            }
            
            r1 = get_register_number(reg1);
            
            if (r1 < 0 || r1 > 15) {
                printf("WARNING: Invalid R1 register %s (must be R0-R15) at address %d\n", reg1, address);
                continue;
            }
            
            int addr6 = addr & 0x3F;
            
            binary_instruction |= (r1 & 0x0F) << R1_SHIFT;
            binary_instruction |= (addr6 & 0x3F);
        }
        
        instruction_memory[address] = binary_instruction;
        address++;
        parsed_count++;
    }
    
    fclose(file);
    return parsed_count;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: %s <assembly_file.txt>\n", argv[0]);
        return 1;
    }
    
    int count = parse_assembly_file(argv[1]);
    
    if (count < 0) {
        printf("Parse failed.\n");
        return 1;
    }
    
    printf("\nParsed %d instructions successfully.\n", count);
    printf("Stored at instruction memory addresses 0 to %d\n", count - 1);
    
    printf("\nInstruction Memory Contents:\n");
    for (int i = 0; i < count; i++) {
        printf("Addr %3d: 0x%04X | ", i, instruction_memory[i]);
        for (int b = 15; b >= 0; b--) {
            printf("%d", (instruction_memory[i] >> b) & 1);
            if (b == 10 || b == 6) printf(" ");
        }
        printf("\n");
    }
    
    return 0;
}
