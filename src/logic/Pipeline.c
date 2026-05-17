#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h> // Included for free()

#include "pipeline.h"

Instruction* FE = NULL;
Instruction* DE = NULL;
Instruction* EX = NULL; 

int8_t value_last_written = 0;
int8_t value_last_written_2 = 0;

int register_last_written_to = -1;
// int memory_last_written_to = -1;
int register_last_written_2 = -1; 
int flush_flag = 0; // Flag to indicate if a flush is needed due to a branch


//must take care of data hazards using forwarding or stall (in ldr we wb).. example if ldr r1 6 ,, add r1 r2 ,, r1 src in 1st but dest in 2nd
//when 1st inst is in exec. the 2nd already finished decode and read the old value,, we want it to read the new one
//when i am executing the 2nd, check if my src is the same as the dest of the 1st
//if yes take the value directly from alu instead of waiting for exec
//in alu make getForwardValue and call it whenever this happens

//str r1 6   mem[6]=r1     ex
//ldr r1 6   r1=mem[6]     de takes old value

void flush(){
    printf("Flushing pipeline stages...\n");
    if(FE != NULL){
        printf("[Flushing] Freeing FE stage instruction memory...\n");
        free(FE);
        FE = NULL;
    }
    if(DE != NULL){
        printf("[Flushing] Freeing DE stage instruction memory...\n");
        free(DE);
        DE = NULL;
    }
    if(EX != NULL){
        printf("[Flushing] Freeing EX stage instruction memory...\n");
        free(EX);
        EX = NULL;
    }
    register_last_written_to = -1;
    register_last_written_2 = -1;
    value_last_written = 0;
    value_last_written_2 = 0;
    flush_flag = 1;
}

void excuteFile() {
    
    printf("Starting memory execution...\n");
  
    int cycle = 0;
    while(1){
        printf("\n --- New Clock Cycle %d---\n", cycle++);
        
        printf("Fetching instruction...\n");
        Instruction* fetched_instruction = fetch_instruction();
        
        FE = fetched_instruction;
        if(FE != NULL){
            if(FE->instruction == 0) {
                printf("Fetched instruction is 0, no instruction found.\n");
            }
            else{
                printf("FE stage instruction: ");
                print_binary(FE->instruction, 16);
                printf("\n");
            }
        }
        else {
            printf("FE stage is empty, will be skipped :).\n");
        }
        if(DE != NULL){
            printf("DE stage instruction: ");
            print_binary(DE->instruction, 16);
            printf("\n");
        } else {
            printf("DE stage is empty, will be skipped :).\n");
        }
        if(EX != NULL){
            printf("EX stage instruction: ");
            print_binary(EX->instruction, 16);
            printf("\n");
        } else {
            printf("EX stage is empty, will be skipped :).\n");
        }

        if(fetched_instruction == NULL && FE == NULL && DE == NULL && EX == NULL){
            printf("All pipeline stages empty and no new instructions. End of program\n");
            print_memory();
            print_all_registers();
            break;
        }

        if(DE != NULL){
            printf("Decoding instruction...\n");
            decode_instruction(DE);
            
        } 

        if(EX != NULL){
            //printf("Executing instruction...\n");
            execute_instruction(EX);
           
        } 

        printf("Shifting pipeline stages (EX <- DE, DE <- FE, FE <- NULL)...\n");
        if (flush_flag) {
            printf("Flush flag is set. Clearing DE and EX stages without shifting FE.\n");
            flush_flag = 0; // Reset the flush flag after handling
        } else {
        EX = DE;
        DE = FE;
        FE = NULL;
    }
    free(FE);
    free(DE);
    free(EX);

    printf("[Pipeline] Exiting excuteMemory(). Execution complete.\n");
}
}


void execute_instruction(Instruction* instruction) {
    //printf("Entering execute_instruction()...\n");
    
    if (instruction == NULL) {
        printf("[Execute] ERROR: Passed instruction is NULL!\n");
        return;
    }

    uint8_t opcode = instruction->opcode;

    if(opcode == OP_ADD || opcode == OP_SUB || opcode == OP_MUL || opcode == OP_EOR) {

        int8_t val1 = instruction->R1_val;
        int8_t val2 = instruction->R2_val;

        if(instruction->R1 == register_last_written_to){
             val1 = value_last_written;
             printf("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }
        if(instruction->R2 == register_last_written_to){
             val2 = value_last_written;
             printf("Forwarding value %d to R%d from previous instruction.\n", val2, register_last_written_to);
        }
        
        printf("Performing ALU operation for opcode %d with R%d: %d and R%d: %d\n", opcode, instruction->R1, val1, instruction->R2, val2);
        int result = perform_alu_operation(opcode, val1, val2);
        
        write_gprs(instruction->R1, result);
        printf("Wrote result %d back to R%d\n", result, instruction->R1);
    }
    else if(opcode == OP_MOVI) {
        printf("Executing MOVI instruction...\n");
        printf("Moving immediate %d into R%d...\n", instruction->immediate, instruction->R1);
        write_gprs(instruction->R1, instruction->immediate);
        printf("MOVI complete. R%d now has value %d\n", instruction->R1, instruction->immediate);
    }
    else if(opcode == OP_BEQZ) {
        printf("Executing BEQZ instruction...\n");
        int8_t val1 = instruction->R1_val;

        if(instruction->R1 == register_last_written_to){
             val1 = value_last_written;
             printf("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }

        printf("Read R%d == %d\n", instruction->R1, val1);
        
        if(val1 == 0) {
            printf("Branch condition MET (R%d == 0). Branching by immediate: %d\n", instruction->R1, instruction->immediate);
            increment_pc_spec(instruction->immediate);

            flush();
        } else {  //not equal
            printf("Branch condition FAILED (R%d != 0). No branch taken.\n", instruction->R1);
        }
    }
    else if(opcode == OP_ANDI) {
        printf("Executing ANDI instruction...\n");
        int8_t val1 = instruction->R1_val;

        if(instruction->R1 == register_last_written_to){
            val1 = value_last_written;
            printf("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }
        printf("Applying AND to R%d: %d with immediate: %d\n", instruction->R1, val1, instruction->immediate);
        
        int result = and(val1, instruction->immediate);
        printf("ANDI result: %d. Writing to R%d...\n", result, instruction->R1);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_SLC) {
        printf("Executing SLC instruction...\n");
        int8_t val1 = instruction->R1_val;

        if(instruction->R1 == register_last_written_to){
            val1 = value_last_written;
            printf("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }
        printf("Shifting Left Circular R%d: %d by immediate: %d\n", instruction->R1, val1, instruction->immediate);
        
        int result = shl_circ(val1, instruction->immediate);
        printf("SLC result: %d. Writing to R%d...\n", result, instruction->R1);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_SRC) {
        printf("Executing SRC instruction...\n");
        int8_t val1 = instruction->R1_val;

        if(instruction->R1 == register_last_written_to){
            val1 = value_last_written;
            printf("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }
        printf("Shifting Right Circular R%d: %d by immediate: %d\n", instruction->R1, val1, instruction->immediate);
        
        int result = shr_circ(val1, instruction->immediate);
        printf("SRC result: %d. Writing to R%d...\n", result, instruction->R1);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_LDR) {
        printf("Executing LDR instruction...\n");
        int address = instruction->immediate;

        printf("Target Memory Address: %d\n", address);
        
        int value = read_data(address);
        printf("Value read from memory: %d. Writing to R%d...\n", value, instruction->R1);
        write_gprs(instruction->R1, value);
    }
    else if(opcode == OP_STR) {
        printf("Executing STR instruction...\n");
        int address = instruction->immediate;
        int8_t val1 = instruction->R1_val;

        if(instruction->R1 == register_last_written_to){
            val1 = value_last_written;
            printf("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }
        printf("Target Memory Address: %d, Value from R%d: %d\n", address, instruction->R1, val1);
        
        write_data(address, val1);
        printf("STR write complete.\n");
    }
    else if(opcode == OP_BR) {
         printf("Executing BR (Unconditional Branch) instruction...\n");
         uint8_t val1 = (uint8_t)read_gprs(instruction->R1);
         uint8_t val2 = (uint8_t)read_gprs(instruction->R2);

         printf("register last written to: R%d, R1: %d, R2: %d\n", register_last_written_to, instruction->R1, instruction->R2);

         if(instruction->R1 == register_last_written_to ){
             val1 = value_last_written;
             printf("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
         }
         if(instruction->R2 == register_last_written_to ){
             val2 = value_last_written;
             printf("Forwarding value %d to R%d from previous instruction.\n", val2, register_last_written_to);
         }
         if (instruction->R1 == register_last_written_2){
             val1 = value_last_written_2;
             printf("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_2);
         }
            if (instruction->R2 == register_last_written_2){
                val2 = value_last_written_2;
                printf("Forwarding value %d to R%d from previous instruction.\n", val2, register_last_written_2);
            }
         printf("Branching to address formed by R%d: %d and R%d: %d\n", instruction->R1, val1, instruction->R2, val2);
         printf("Current PC: %d\n", rf->PC);
         printf("PC updated to new branch target address: %d\n", rf->PC);
        // set_pc(((uint16_t)val1 << 8) | val2);
        set_pc(((uint16_t)val1 << 8) | (uint8_t)val2);
         flush();
     }
    else {
        printf("ERROR: Unknown opcode encountered: %d\n", opcode);
    }
    
    if(opcode == OP_ADD || opcode == OP_SUB || opcode == OP_MUL || opcode == OP_MOVI || opcode == OP_ANDI ||opcode == OP_EOR || 
        opcode == OP_SLC || opcode == OP_SRC || opcode == OP_LDR ) {
        printf("laila");
        register_last_written_2 = register_last_written_to;
        register_last_written_to = instruction->R1;
        value_last_written_2 = value_last_written;
        value_last_written = read_gprs(instruction->R1);

     } else {
         register_last_written_to = -1; // No register written
     }
    //  if(opcode == OP_STR) {
    //     memory_last_written_to = instruction->immediate;
    //     value_last_written = read_gprs(instruction->R1);
    //  } else {
    //      memory_last_written_to = -1; // No memory address written
    //  }


    printf("Finished Execution\n");
}

int8_t perform_alu_operation(uint8_t opcode, int8_t R1, int8_t R2) {
    int8_t result = 0;
    
    switch(opcode) {
        case OP_ADD:
            printf("Executing ADD instruction... [ALU]\n");
            result = add(R1, R2);
            printf("add() result: %d\n", result);
            return result;
        case OP_SUB:
            printf("Executing SUB instruction... [ALU]\n");
            result = subtract(R1, R2);
            printf("subtract() result: %d\n", result);
            return result;
        case OP_MUL:
            printf("Executing MUL instruction... [ALU]\n");
            result = multiply(R1, R2);
            printf("multiply() result: %d\n", result);
            return result;
        case OP_EOR:
            printf("Executing EOR instruction... [ALU]\n");
            result = eor(R1, R2);
            printf("eor() result: %d\n", result);
            return result;
        default:
            printf("ERROR: Unknown ALU opcode %d. Returning 0.\n", opcode);
            return 0;
    }
}
