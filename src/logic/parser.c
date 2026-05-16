// File reader & bit-concatenator
// ...implementation details...
#include "parser.h"
//#include "../hardware/memory.h"

//extern struct HardwareMemory* mem;

int get_opcode(const char* op) {
    if (strcmp(op, "ADD") == 0) return OP_ADD;
    if (strcmp(op, "SUB") == 0) return OP_SUB;
    if (strcmp(op, "MUL") == 0) return OP_MUL;
    if (strcmp(op, "MOVI") == 0) return OP_MOVI;
    if (strcmp(op, "BEQZ") == 0) return OP_BEQZ;
    if (strcmp(op, "ANDI") == 0) return OP_ANDI;
    if (strcmp(op, "EOR") == 0) return OP_EOR;
    if (strcmp(op, "BR") == 0) return OP_BR;
    if (strcmp(op, "SLC") == 0) return OP_SLC;
    if (strcmp(op, "SRC") == 0) return OP_SRC;
    if (strcmp(op, "LDR") == 0) return OP_LDR;
    if (strcmp(op, "STR") == 0) return OP_STR;
    return -1;
}

int get_register_number(const char* reg_str) { // register string =r 12
    if (reg_str[0] != 'R' && reg_str[0] != 'r') return -1;
    const char *reg_num = reg_str + 1;   // pointer reg num now points to 12
    return atoi(reg_num);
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

int parse_assembly_file(const char* filename) {   //maybe pass the instruction mem as a parameter 
    FILE* file;
    char line[256];
    int address = 0;
    int instructionCount = 0;
        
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
        //leh ma syntax error w 5alas ??!!
        for (int i = 0; line[i]; i++) {
            line[i] = toupper(line[i]);
        }
        
        char opcode_str[10];
        char args[100];

        if (sscanf(line, "%9s %[^\n]", opcode_str, args) < 1) {
            continue;
        }
        
        int opcode = get_opcode(opcode_str);
        if (opcode == -1) {
            printf("WARNING: Unknown instruction '%s' at address %d\n", opcode_str, address);
            continue;
        }
        
        uint16_t binary_instruction = 0;
        binary_instruction |= (opcode & 0x0F) << OPCODE_SHIFT;  //4 bits for opcode and the rest are zeroes
        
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
            
            if (r1 < 0 || r1 > 63) {
                printf("WARNING: Invalid R1 register %s (must be R0-R63) at address %d\n", reg1, address);
                continue;
            }
            if (r2 < 0 || r2 > 63) {
                printf("WARNING: Invalid R2 register %s (must be R0-R63) at address %d\n", reg2, address);
                continue;
            }
            binary_instruction |= (r1 & 0x3F) << R1_SHIFT;   //binary instr now contains the opcode and r1
            binary_instruction |= (r2 & 0x3F);   // now contains everything
        }
        // I-Format: MOVI, BEQZ, ANDI, SLC, SRC
        else if (opcode == OP_MOVI || opcode == OP_BEQZ || opcode == OP_ANDI || 
                 opcode == OP_SLC || opcode == OP_SRC ||opcode == OP_LDR || opcode == OP_STR) {
            
            char reg1[4];
            int imm;   //immediate is always signed except in shifts
            int r1;
            
            if (sscanf(args, "%3s %d", reg1, &imm) != 2) {
                printf("WARNING: Invalid I-format instruction at address %d\n", address);
                continue;
            }
            
            r1 = get_register_number(reg1);
            
            if (r1 < 0 || r1 > 63) {
                printf("WARNING: Invalid R1 register %s (must be R0-R63) at address %d\n", reg1, address);
                continue;
            }
            
            int imm6 = imm & 0x3F;
            
            binary_instruction |= (r1 & 0x3F) << R1_SHIFT;
            binary_instruction |= (imm6 & 0x3F);
        }
        
        write_instruction(address, binary_instruction);
        address++;
        instructionCount++;
    }
    
    fclose(file);
    return instructionCount;  //instruction count?? why are we returning it? testing?
}

// int main(int argc, char* argv[]) {
//     if (argc < 2) {
//         printf("Usage: %s <assembly_file.txt>\n", argv[0]);
//         return 1;
//     }

//     init_memory();

//     int count = parse_assembly_file(argv[1]);

//     if (count < 0) {
//         printf("Parse failed.\n");
//         return 1;
//     }

//     printf("\nParsed %d instructions successfully.\n", count);
//     printf("Stored at instruction memory addresses 0 to %d\n", count - 1);

//     printf("\nInstruction Memory Contents:\n");
//     print_memory();

//     return 0;
// }   /*
// // LDR and STR
//         else if (opcode == OP_LDR || opcode == OP_STR) {  //okay but why arent they with the other i formats
//             char reg1[4];
//             int addr;
//             int r1;
            
//             if (sscanf(args, "%3s %d", reg1, &addr) != 2) {
//                 printf("WARNING: Invalid LDR/STR instruction at address %d\n", address);
//                 continue;
//             }
            
//             r1 = get_register_number(reg1);
            
//             if (r1 < 0 || r1 > 63) {   //why ?? supposed to be 0 to 63
//                 printf("WARNING: Invalid R1 register %s (must be R0-R63) at address %d\n", reg1, address);
//                 continue;
//             }
            
//             int addr6 = addr & 0x3F;
            
//             binary_instruction |= (r1 & 0x3F) << R1_SHIFT;
//             binary_instruction |= (addr6 & 0x3F);
//         }*/