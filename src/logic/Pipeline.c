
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
// int register_last_written_to_2 = -1;
// int8_t value_last_written_2 = 0;
int8_t value_last_written = 0; 


// int flush_flag = 0;


//must take care of data hazards using forwarding or stall (in ldr we wb).. example if ldr r1 6 ,, add r1 r2 ,, r1 src in 1st but dest in 2nd
//when 1st inst is in exec. the 2nd already finished decode and read the old value,, we want it to read the new one
//when i am executing the 2nd, check if my src is the same as the dest of the 1st
//if yes take the value directly from alu instead of waiting for exec
//in alu make getForwardValue and call it whenever this happens

//str r1 6   mem[6]=r1     ex
//ldr r1 6   r1=mem[6]     de takes old value

void flush(){
    gui_log("[Pipeline] Flushing pipeline stages...\n");
    if(FE != NULL){
        gui_log("[Flushing] Freeing FE stage instruction memory...\n");
        FE = NULL;
    }
    if(DE != NULL){
        gui_log("[Flushing] Freeing DE stage instruction memory...\n");
        DE = NULL;
    }
    if(EX != NULL){
        gui_log("[Flushing] Freeing EX stage instruction memory...\n");
        EX = NULL;
    }
    // flush_flag = 1;

}

bool execute_single_cycle() {
    
    gui_log("Starting Execution...\n");
  
    int cycle = 0;

        gui_log("\n --- New Clock Cycle %d---\n", cycle++);
        gui_log("Current PC: %d\n", rf->PC);
        gui_log("Fetching instruction...\n");
        Instruction* fetched_instruction = fetch_instruction();
        
        FE = fetched_instruction;
        // if(FE != NULL){
        //     if(FE->instruction == 0) {
        //         gui_log("Fetched instruction is 0, no instruction found.\n");
        //     }
        //     else{
        //         gui_log("FE stage instruction: ");
        //         print_binary(FE->instruction, 16);
        //         gui_log("\n");
        //     }
        // }
        // else {
        //     gui_log("FE stage is empty, will be skipped :).\n");
        // }
        // if(DE != NULL){
        //     gui_log("DE stage instruction: ");
        //     print_binary(DE->instruction, 16);
        //     gui_log("\n");
        // } else {
        //     gui_log("DE stage is empty, will be skipped :).\n");
        // }
        // if(EX != NULL){
        //     gui_log("EX stage instruction: ");
        //     print_binary(EX->instruction, 16);
        //     gui_log("\n");
        // } else {
        //     gui_log("EX stage is empty, will be skipped :).\n");
        // }

        if(FE != NULL){
            if(FE->instruction == 0) {
                gui_log("Fetched instruction is 0, no instruction found.\n");
            } else {
                char bin_str[17];
                get_binary_string(FE->instruction, 16, bin_str);
                gui_log("FE stage instruction: %s", bin_str);
            }
        }
        
        if(DE != NULL){
            char bin_str[17];
            get_binary_string(DE->instruction, 16, bin_str);
            gui_log("DE stage instruction: %s", bin_str);
        }
        
        if(EX != NULL){
            char bin_str[17];
            get_binary_string(EX->instruction, 16, bin_str);
            gui_log("EX stage instruction: %s", bin_str);
        }

        if(fetched_instruction == NULL && FE == NULL && DE == NULL && EX == NULL){
            gui_log("All pipeline stages empty and no new instructions. End of program\n");
            print_memory();
            print_all_registers();
            return false;
        }

        if(DE != NULL){
            gui_log("Decoding instruction...\n");
            decode_instruction(DE);
            
        } 

        if(EX != NULL){
            //gui_log("Executing instruction...\n");
            execute_instruction(EX);
           
        } 

        gui_log("Shifting pipeline stages (EX <- DE, DE <- FE, FE <- NULL)...\n");
        EX = DE;
        DE = FE;
        FE = NULL;

    return true;

}

void execute_instruction(Instruction* instruction) {
    //gui_log("Entering execute_instruction()...\n");
    
    if (instruction == NULL) {
        gui_log("[Execute] ERROR: Passed instruction is NULL!\n");
        return;
    }

    uint8_t opcode = instruction->opcode;

    if(opcode == OP_ADD || opcode == OP_SUB || opcode == OP_MUL || opcode == OP_EOR) {

        int8_t val1 = instruction->R1_val;
        int8_t val2 = instruction->R2_val;

        if(instruction->R1 == register_last_written_to){
             val1 = value_last_written;
             gui_log("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }
        if(instruction->R2 == register_last_written_to){
             val2 = value_last_written;
             gui_log("Forwarding value %d to R%d from previous instruction.\n", val2, register_last_written_to);
        }
        
        gui_log("Performing ALU operation for opcode %d with R%d: %d and R%d: %d\n", opcode, instruction->R1, val1, instruction->R2, val2);
        int result = perform_alu_operation(opcode, val1, val2);
        
        write_gprs(instruction->R1, result);
        gui_log("Wrote result %d back to R%d\n", result, instruction->R1);
    }
    else if(opcode == OP_MOVI) {
        gui_log("Executing MOVI instruction...\n");
        gui_log("Moving immediate %d into R%d...\n", instruction->immediate, instruction->R1);
        write_gprs(instruction->R1, instruction->immediate);
        gui_log("MOVI complete. R%d now has value %d\n", instruction->R1, instruction->immediate);
    }
    else if(opcode == OP_BEQZ) {
        gui_log("Executing BEQZ instruction...\n");
        int8_t val1 = instruction->R1_val;

        if(instruction->R1 == register_last_written_to){
             val1 = value_last_written;
             gui_log("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }

        gui_log("Read R%d == %d\n", instruction->R1, val1);
        
        if(val1 == 0) {
            gui_log("Branch condition MET (R%d == 0). Branching by immediate: %d\n", instruction->R1, instruction->immediate);
            int16_t new_pc = instruction->original_pc + 1 + instruction->immediate; 
            set_pc(new_pc);
            flush();
        } else {
            gui_log("Branch condition FAILED (R%d != 0). No branch taken.\n", instruction->R1);
        }
    }
    else if(opcode == OP_ANDI) {
        gui_log("Executing ANDI instruction...\n");
        int8_t val1 = instruction->R1_val;

        if(instruction->R1 == register_last_written_to){
            val1 = value_last_written;
            gui_log("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }
        gui_log("Applying AND to R%d: %d with immediate: %d\n", instruction->R1, val1, instruction->immediate);
        
        int result = and(val1, instruction->immediate);
        gui_log("ANDI result: %d. Writing to R%d...\n", result, instruction->R1);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_SLC) {
        gui_log("Executing SLC instruction...\n");
        int8_t val1 = instruction->R1_val;

        if(instruction->R1 == register_last_written_to){
            val1 = value_last_written;
            gui_log("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }
        gui_log("Shifting Left Circular R%d: %d by immediate: %d\n", instruction->R1, val1, instruction->immediate);
        
        int result = shl_circ(val1, instruction->immediate);
        gui_log("SLC result: %d. Writing to R%d...\n", result, instruction->R1);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_SRC) {
        gui_log("Executing SRC instruction...\n");
        int8_t val1 = instruction->R1_val;

        if(instruction->R1 == register_last_written_to){
            val1 = value_last_written;
            gui_log("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }
        gui_log("Shifting Right Circular R%d: %d by immediate: %d\n", instruction->R1, val1, instruction->immediate);
        
        int result = shr_circ(val1, instruction->immediate);
        gui_log("SRC result: %d. Writing to R%d...\n", result, instruction->R1);
        write_gprs(instruction->R1, result);
    }
    else if(opcode == OP_LDR) {
        gui_log("Executing LDR instruction...\n");
        int address = instruction->immediate;

        gui_log("Target Memory Address: %d\n", address);
        
        int value = read_data(address);
        gui_log("Value read from memory: %d. Writing to R%d...\n", value, instruction->R1);
        write_gprs(instruction->R1, value);
    }
    else if(opcode == OP_STR) {
        gui_log("Executing STR instruction...\n");
        int address = instruction->immediate;
        int8_t val1 = instruction->R1_val;

        if(instruction->R1 == register_last_written_to){
            val1 = value_last_written;
            gui_log("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
        }
        gui_log("Target Memory Address: %d, Value from R%d: %d\n", address, instruction->R1, val1);
        
        write_data(address, val1);
        gui_log("STR write complete.\n");
    }
    else if(opcode == OP_BR) {
         gui_log("Executing BR (Unconditional Branch) instruction...\n");
         uint8_t val1 = (uint8_t)instruction->R1_val;
         uint8_t val2 = (uint8_t)instruction->R2_val;

         gui_log("register last written to: R%d, R1: %d, R2: %d\n", register_last_written_to, instruction->R1, instruction->R2);

         if(instruction->R1 == register_last_written_to){
             val1 = value_last_written;
             gui_log("Forwarding value %d to R%d from previous instruction.\n", val1, register_last_written_to);
         }
         if(instruction->R2 == register_last_written_to){
             val2 = value_last_written;
             gui_log("Forwarding value %d to R%d from previous instruction.\n", val2, register_last_written_to);
         }
         gui_log("Branching to address formed by R%d: %d and R%d: %d\n", instruction->R1, val1, instruction->R2, val2);
         gui_log("Current PC: %d\n", rf->PC);
         gui_log("PC updated to new branch target address: %d\n", rf->PC);
         //set_pc(((uint16_t)val1 << 8) | val2);
         set_pc(((uint16_t)val1 << 8) | (uint8_t)val2);
         flush();
     }
    else {
        gui_log("ERROR: Unknown opcode encountered: %d\n", opcode);
    }
    
    if(opcode == OP_ADD || opcode == OP_SUB || opcode == OP_MUL || opcode == OP_MOVI || opcode == OP_ANDI ||opcode == OP_EOR || 
        opcode == OP_SLC || opcode == OP_SRC || opcode == OP_LDR ) {
        // register_last_written_to_2 = register_last_written_to;
        // value_last_written_2 = value_last_written;
        register_last_written_to = instruction->R1;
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
    gui_log("Finished Execution\n");
}

int8_t perform_alu_operation(uint8_t opcode, int8_t R1, int8_t R2) {
    int8_t result = 0;
    
    switch(opcode) {
        case OP_ADD:
            gui_log("Executing ADD instruction... [ALU]\n");
            result = add(R1, R2);
            gui_log("add() result: %d\n", result);
            return result;
        case OP_SUB:
            gui_log("Executing SUB instruction... [ALU]\n");
            result = subtract(R1, R2);
            gui_log("subtract() result: %d\n", result);
            return result;
        case OP_MUL:
            gui_log("Executing MUL instruction... [ALU]\n");
            result = multiply(R1, R2);
            gui_log("multiply() result: %d\n", result);
            return result;
        case OP_EOR:
            gui_log("Executing EOR instruction... [ALU]\n");
            result = eor(R1, R2);
            gui_log("eor() result: %d\n", result);
            return result;
        default:
            gui_log("ERROR: Unknown ALU opcode %d. Returning 0.\n", opcode);
            return 0;
    }
}