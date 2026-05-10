#include <stdio.h>
#include <stdint.h>

#include "hardware/memory.h"
#include "hardware/registerFile.h"
#include "logic/pipeline.h"

static void print_registers(void) {
	for (int i = 0; i < 64; i++) {
		printf("R%-2d = 0x%02X\n", i, read_gprs(i));
	}
}

static void print_data_memory(void) {
	for (int i = 0; i < 2048; i++) {
		printf("MEM[%4d] = 0x%02X\n", i, read_data((uint16_t)i));
	}
}

int main(void) {
	init_memory();
	init_register_file();

	run_processor();

	printf("\nFinal Register State\n");
	print_registers();

	printf("\nFinal Data Memory State\n");
	print_data_memory();

	return 0;
}