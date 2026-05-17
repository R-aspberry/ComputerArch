#include <stdio.h>
#include <stdint.h>
#include "hardware/memory.h"
#include "hardware/registerFile.h"
#include "logic/pipeline.h"

int main() {

    runAll("test_program.asm"); 
    return 0;
}

void runAll(char* fileName){

    init_memory();
    init_register_file();

    parse_assembly_file(fileName);

    excuteFile(fileName); 
}