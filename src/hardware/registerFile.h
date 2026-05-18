#ifndef REGISTER_FILE_H
#define REGISTER_FILE_H

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

extern void gui_log(const char *format, ...);

struct RegisterFile {
    int8_t GPRS[64];   // 64 x 8-bit general purpose registers
    uint8_t SREG;       // Status register (5 bits used: C, V, N, S, Z)
    uint16_t PC;        // 16-bit program counter
};

extern struct RegisterFile* rf;

void init_register_file(void);

int8_t read_gprs(int index);
void write_gprs(int index, int8_t value);

void update_c(int value);
void update_v(int value);
void update_n(int value);
void update_s(int value);
void update_z(int value);

void increment_pc(void);
void increment_pc_spec(int8_t  offset);
void set_pc(int16_t new_pc);

void print_all_registers();
void print_sreg();

// uint8_t get_sreg(void);  //if we need it in prinfing 
//getters for individual flags if we need them in printfing

#endif