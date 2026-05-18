#include <stdio.h>
#include <stdint.h>
#include "hardware/memory.h"
#include "hardware/registerFile.h"
#include "logic/pipeline.h"
#include "logic/parser.h"

void runAll(char* fileName){

    init_memory();
    init_register_file();

    parse_assembly_file(fileName);

    excuteFile(); 
}

int main() {

    runAll("program_test.txt"); 
    return 0;
}

