#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h> // Included for free()

#include "pipeline.h"

Instruction* FE = NULL;
Instruction* DE = NULL;
Instruction* EX = NULL; 

int register_last_written_to = -1; 


//must take care of data hazards using forwarding or stall (in ldr we wb).. example if ldr r1 6 ,, add r1 r2 ,, r1 src in 1st but dest in 2nd
//when 1st inst is in exec. the 2nd already finished decode and read the old value,, we want it to read the new one
//when i am executing the 2nd, check if my src is the same as the dest of the 1st
//if yes take the value directly from alu instead of waiting for exec
//in alu make getForwardValue and call it whenever this happens

//str r1 6   mem[6]=r1     ex
//ldr r1 6   r1=mem[6]     de takes old value

void flush(){
    printf("[Pipeline] Flushing pipeline stages...\n");
    if(FE != NULL){
        printf("[Pipeline] Freeing FE stage instruction memory...\n");
        free(FE);
        FE = NULL;
    }
    if(DE != NULL){
        printf("[Pipeline] Freeing DE stage instruction memory...\n");
        free(DE);
        DE = NULL;
    }
    if(EX != NULL){
        printf("[Pipeline] Freeing EX stage instruction memory...\n");
        free(EX);
        EX = NULL;
    }
}

void excuteFile(char* fileName) {
    
    printf("Starting memory execution...\n");
  
    int cycle = 0;
    while(1){
        printf("\n --- New Clock Cycle %d---\n", cycle++);
        printf("[Pipeline] Current stage states -> FE: %p, DE: %p, EX: %p\n", (void*)FE, (void*)DE, (void*)EX);
        
        printf("Attempting to fetch instruction...\n");
        Instruction* fetched_instruction = fetch_instruction();
        printf("Fetch returned: %p\n", (void*)fetched_instruction);
        
        FE = fetched_instruction;
        
        if(fetched_instruction == NULL && FE == NULL && DE == NULL && EX == NULL){
            printf("All pipeline stages empty and no new instructions. End of program\n");
            print_memory();
            print_all_registers();
            break;
        }

        if(DE != NULL){
            printf("Decoding instruction...\n");
            decode_instruction(DE);
            printf("[Pipeline] Freeing DE instruction memory...\n");   //no need???
            
        } else {
            printf("DE stage is empty, skipping decode.\n");
        }

        if(EX != NULL){
            printf("Executing instruction...\n");
            execute_instruction(EX);
            printf("Freeing EX instruction memory...\n");
           
        } else {
            printf("EX stage is empty, skipping execute.\n");
        }

        printf("Shifting pipeline stages (EX <- DE, DE <- FE, FE <- NULL)...\n");
        EX = DE;
        DE = FE;
        FE = NULL;
    }
    free(FE);
    free(DE);
    free(EX);

    printf("[Pipeline] Exiting excuteMemory(). Execution complete.\n");
}

void execute_instruction(Instruction* instruction) {
    printf("Entering execute_instruction()...\n");
    
    if (instruction == NULL) {
        printf("[Execute] ERROR: Passed instruction is NULL!\n");
        return;
    }

    uint8_t opcode = instruction->opcode;
    printf("[Execute] Instruction Details -> Opcode: %d, R1: %d, R2: %d, Immediate: %d\n", 
           opcode, instruction->R1, instruction->R2, instruction->immediate);

     if(opcode == OP_ADD || opcode == OP_SUB || opcode == OP_MUL || opcode == OP_MOVI || opcode == OP_ANDI ||opcode == OP_EOR || 
        opcode == OP_SLC || opcode == OP_SRC || opcode == OP_LDR || opcode == OP_STR) {
         register_last_written_to = instruction->R1;
     } 

    if(opcode == OP_ADD || opcode == OP_SUB || opcode == OP_MUL || opcode == OP_EOR) {
        printf("---ALU operation---\n");
        int8_t val1 = read_gprs(instruction->R1);
        int8_t val2 = read_gprs(instruction->R2);
        printf("Read GPRs -> R1(%d): %d, R2(%d): %d\n", instruction->R1, val1, instruction->R2, val2);
        
        int result = perform_alu_operation(opcode, val1, val2);
        printf("Returned ALU result: %d\n", result);
        
        write_gprs(instruction->R1, result);
        printf("Wrote result %d back to R%d\n", result, instruction->R1);
    }
    else if(opcode == OP_MOVI) {
        printf("Identified MOVI operation.\n");
        printf("Moving immediate %d into R%d...\n", instruction->immediate, instruction->R1);
        write_gprs(instruction->R1, instruction->immediate);
        printf("MOVI complete. R%d now has value %d\n", instruction->R1, instruction->immediate);
    }
    else if(opcode == OP_BEQZ) {
        printf("Identified BEQZ operation.\n");
        int8_t r1_val = read_gprs(instruction->R1);
        printf("Read R1(%d) == %d\n", instruction->R1, r1_val);
        
        if(r1_val == 0) {
            printf("Branch condition MET (R1 == 0). Branching by immediate: %d\n", instruction->immediate);
            increment_pc_spec(instruction->immediate);
            flush();
        } else {
            printf("Branch condition FAILED (R1 != 0). No branch taken.\n");
        }
    }
    else if(opcode == OP_ANDI) {
        printf("Identified ANDI operation.\n");
        int8_t r1_val = read_gprs(instruction->R1);
        printf("Applying AND to R1(%d): %d with immediate: %d\n", instruction->R1, r1_val, instruction->immediate);
        
        int result = and(r1_val, instruction->immediate);
        printf("ANDI result: %d. Writing to R1(%d)...\n", result, instruction->R1);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_SLC) {
        printf("Identified SLC operation.\n");
        int8_t r1_val = read_gprs(instruction->R1);
        printf("Shifting Left Circular R1(%d): %d by immediate: %d\n", instruction->R1, r1_val, instruction->immediate);
        
        int result = shl_circ(r1_val, instruction->immediate);
        printf("SLC result: %d. Writing to R1(%d)...\n", result, instruction->R1);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_SRC) {
        printf("Identified SRC operation.\n");
        int8_t r1_val = read_gprs(instruction->R1);
        printf("Shifting Right Circular R1%d: %d by immediate: %d\n", instruction->R1, r1_val, instruction->immediate);
        
        int result = shr_circ(r1_val, instruction->immediate);
        printf("SRC result: %d. Writing to R1%d...\n", result, instruction->R1);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_LDR) {
        printf("Identified LDR operation.\n");
        int address = instruction->immediate;
        printf("Target Memory Address: %d\n", address);
        
        int value = read_data(address);
        printf("Value read from memory: %d. Writing to R1(%d)...\n", value, instruction->R1);
        write_gprs(instruction->R1, value);
    }
    else if(opcode == OP_STR) {
        printf("Identified STR operation.\n");
        int address = instruction->immediate;
        int value = read_gprs(instruction->R1);
        printf("Target Memory Address: %d, Value from R1(%d): %d\n", address, instruction->R1, value);
        
        write_data(address, value);
        printf("STR write complete.\n");
    }
    else if(opcode == OP_BR) {
        printf("Identified BR (Unconditional Branch) operation.\n");
        int8_t val1 = read_gprs(instruction->R1);
        int8_t val2 = read_gprs(instruction->R2);
        printf("Branching to address formed by R1(%d): %d and R2(%d): %d\n", instruction->R1, val1, instruction->R2, val2);
        set_pc(((uint16_t)val1 << 8) | val2);
        flush();
    }
    else {
        printf("ERROR: Unknown opcode encountered: %d\n", opcode);
    }
    
    printf("Exiting execute_instruction().\n");
}

int8_t perform_alu_operation(uint8_t opcode, int8_t R1, int8_t R2) {
    printf("Entering perform_alu_operation() -> Opcode: %d, Input1: %d, Input2: %d\n", opcode, R1, R2);
    int8_t result = 0;
    
    switch(opcode) {
        case OP_ADD:
            printf("[ALU] Routing to add()...\n");
            result = add(R1, R2);
            printf("add() result: %d\n", result);
            return result;
        case OP_SUB:
            printf("[ALU] Routing to subtract()...\n");
            result = subtract(R1, R2);
            printf("subtract() result: %d\n", result);
            return result;
        case OP_MUL:
            printf("[ALU] Routing to multiply()...\n");
            result = multiply(R1, R2);
            printf("multiply() result: %d\n", result);
            return result;
        case OP_EOR:
            printf("[ALU] Routing to eor()...\n");
            result = eor(R1, R2);
            printf("eor() result: %d\n", result);
            return result;
        default:
            printf("ERROR: Unknown ALU opcode %d. Returning 0.\n", opcode);
            return 0;
    }
}
