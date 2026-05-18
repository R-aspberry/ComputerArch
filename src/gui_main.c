#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h> 
#include <unistd.h> 
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include "hardware/memory.h"
#include "hardware/registerFile.h"
#include "logic/pipeline.h"
#include "logic/parser.h"

// --- Color Definitions ---
SDL_Color C_BG      = {30, 30, 46, 255};   
SDL_Color C_PANEL   = {49, 50, 68, 255};   
SDL_Color C_ACCENT  = {137, 180, 250, 255}; 
SDL_Color C_TEXT    = {205, 214, 244, 255}; 
SDL_Color C_GREEN   = {166, 227, 161, 255}; 
SDL_Color C_RED     = {243, 139, 168, 255}; 
SDL_Color C_YELLOW  = {249, 226, 175, 255};
SDL_Color C_PINK    = {255, 105, 180, 255}; 
SDL_Color C_MINT    = {166, 227, 161, 255}; 

#define MAX_LOG_LINES 5000
static char log_buffer[MAX_LOG_LINES][128]; 
static int log_count = 0;
static int log_scroll_offset = 0; 

extern int register_last_written_to;
extern int8_t value_last_written;

// --- User Logic Helpers ---
char* get_operation(Instruction* inst){
    if (!inst) return "---";
    switch(inst->opcode) {
        case OP_ADD: return "ADD"; case OP_SUB: return "SUB"; case OP_MUL: return "MUL";
        case OP_MOVI: return "MOVI"; case OP_BEQZ: return "BEQZ"; case OP_ANDI: return "ANDI";
        case OP_EOR:  return "EOR"; case OP_BR:   return "BR"; case OP_SLC:  return "SLC";
        case OP_SRC:  return "SRC"; case OP_LDR:  return "LDR"; case OP_STR:  return "STR";
        default: return "???";
    }
}

// Safely peeks at the raw 16-bit binary before it has been formally decoded!
const char* safe_peek_opcode(uint16_t raw_instruction) {
    uint8_t op = (raw_instruction >> 12) & 0xF;
    switch(op) {
        case OP_ADD: return "ADD"; case OP_SUB: return "SUB"; case OP_MUL: return "MUL";
        case OP_MOVI: return "MOVI"; case OP_BEQZ: return "BEQZ"; case OP_ANDI: return "ANDI";
        case OP_EOR:  return "EOR"; case OP_BR:   return "BR"; case OP_SLC:  return "SLC";
        case OP_SRC:  return "SRC"; case OP_LDR:  return "LDR"; case OP_STR:  return "STR";
        default: return "???";
    }
}

uint8_t get_opcodegui(Instruction* inst){ return inst ? inst->opcode : 0; }
int get_immediate(Instruction* inst){ return inst ? inst->immediate : 0; }

int get_register_numbergui(Instruction* inst, int x){
    if (!inst) return -1;
    if(x == 1) return inst->R1;
    if(x == 2) return inst->R2;
    return -1;
}

int8_t get_register_valuegui(Instruction* inst, int x){
    if (!inst) return 0;
    if(x == 1) return inst->R1_val;
    if(x == 2) return inst->R2_val;
    return 0;
}

typedef enum { TAB_MAIN, TAB_REGISTER, TAB_MEMORY, TAB_LOG } AppTab;

// --- UI Helper Functions ---
void to_bin_str(uint16_t val, char* buf) {
    for (int i = 0; i < 16; i++) buf[i] = ((val >> (15 - i)) & 1) ? '1' : '0';
    buf[16] = '\0';
}

void gui_log(const char *format, ...) {
    char temp[1024]; va_list args;
    va_start(args, format); vsnprintf(temp, sizeof(temp), format, args); va_end(args);

    char *start = temp; char *end;
    while ((end = strchr(start, '\n')) != NULL) {
        if (log_count >= MAX_LOG_LINES) return;
        int len = end - start;
        if (len > 127) len = 127;
        strncpy(log_buffer[log_count], start, len);
        log_buffer[log_count][len] = '\0';
        log_count++; start = end + 1;
    }
    if (*start != '\0' && log_count < MAX_LOG_LINES) {
        strncpy(log_buffer[log_count], start, 127);
        log_buffer[log_count][127] = '\0';
        log_count++;
    }
}

void fill_rect(SDL_Renderer *r, SDL_Rect rect, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a); SDL_RenderFillRect(r, &rect);
}

void stroke_rect(SDL_Renderer *r, SDL_Rect rect, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a); SDL_RenderDrawRect(r, &rect);
}

void draw_text(SDL_Renderer *r, TTF_Font *f, int x, int y, SDL_Color c, const char *t) {
    if (!f || !t || t[0] == '\0') return;
    SDL_Surface *s = TTF_RenderUTF8_Blended(f, t, c); if (!s) return;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(r, s);
    SDL_Rect d = {x, y, s->w, s->h};
    SDL_RenderCopy(r, tex, NULL, &d);
    SDL_DestroyTexture(tex); SDL_FreeSurface(s);
}

void draw_button(SDL_Renderer *r, TTF_Font *f, SDL_Rect rect, const char *label, SDL_Color bg, SDL_Color fg, bool is_active) {
    fill_rect(r, rect, bg);
    if (is_active) stroke_rect(r, rect, C_TEXT); 
    draw_text(r, f, rect.x + 15, rect.y + 10, fg, label); 
}

void draw_arrow_right(SDL_Renderer *r, int x, int y, int length, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderDrawLine(r, x, y, x + length, y);
    SDL_RenderDrawLine(r, x + length, y, x + length - 10, y - 6);
    SDL_RenderDrawLine(r, x + length, y, x + length - 10, y + 6);
}
void draw_arrow_up(SDL_Renderer *r, int x, int y, int length, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderDrawLine(r, x, y, x, y - length);
    SDL_RenderDrawLine(r, x, y - length, x - 6, y - length + 10);
    SDL_RenderDrawLine(r, x, y - length, x + 6, y - length + 10);
}

// --- Main Application ---
int main(int argc, char **argv) {
    (void)argc; (void)argv;

    SDL_Init(SDL_INIT_VIDEO); TTF_Init();
    SDL_Window *win = SDL_CreateWindow("CPU Pipeline Simulator", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1200, 800, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    
    TTF_Font *f_sml = TTF_OpenFont("assets/font.ttf", 14);
    TTF_Font *f_reg = TTF_OpenFont("assets/font.ttf", 18);
    TTF_Font *f_bold = TTF_OpenFont("assets/font.ttf", 24);

    bool running = true;
    bool program_loaded = false;
    AppTab current_tab = TAB_LOG; // Start on Log

    bool auto_run = false;
    int run_speed_ms = 500; 
    Uint32 last_tick_time = 0;
    
    // NEW: Track clock cycles strictly for the GUI Dashboard
    int gui_cycle_count = 0; 

    SDL_Rect tab_main_btn = {50, 15, 150, 40};
    SDL_Rect tab_reg_btn  = {210, 15, 160, 40};
    SDL_Rect tab_mem_btn  = {380, 15, 150, 40};
    SDL_Rect tab_log_btn  = {540, 15, 150, 40};
    
    SDL_Rect cp_panel  = {20, 70, 1160, 60}; 
    SDL_Rect btn_start = {150, 80, 100, 40};
    SDL_Rect btn_stop  = {260, 80, 100, 40};
    SDL_Rect btn_step  = {370, 80, 100, 40};
    SDL_Rect btn_reset = {480, 80, 100, 40};
    SDL_Rect btn_fast  = {590, 80, 100, 40};
    SDL_Rect btn_slow  = {700, 80, 100, 40};

    // Shorter terminal rect to make room for bottom boxes
    SDL_Rect term_rect = {50, 150, 1100, 500};

    init_memory(); init_register_file();
    
    int parse_result = parse_assembly_file("test_program.asm");
    if (parse_result <= 0) parse_result = parse_assembly_file("./test_program.asm");
    if (parse_result <= 0) parse_result = parse_assembly_file("src/test_program.asm");
    if (parse_result > 0) { program_loaded = true; gui_log(">> System Initialized. Loaded test_program.asm\n"); }
    
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            
            if (ev.type == SDL_MOUSEWHEEL && current_tab == TAB_LOG) {
                if (ev.wheel.y > 0) log_scroll_offset++; 
                else if (ev.wheel.y < 0) log_scroll_offset--; 
                if (log_scroll_offset < 0) log_scroll_offset = 0;
            }

            if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
                int mx = ev.button.x, my = ev.button.y;
                
                if (my >= 15 && my <= 55) {
                    if (mx >= tab_main_btn.x && mx <= tab_main_btn.x + tab_main_btn.w) current_tab = TAB_MAIN;
                    else if (mx >= tab_reg_btn.x && mx <= tab_reg_btn.x + tab_reg_btn.w) current_tab = TAB_REGISTER;
                    else if (mx >= tab_mem_btn.x && mx <= tab_mem_btn.x + tab_mem_btn.w) current_tab = TAB_MEMORY;
                    else if (mx >= tab_log_btn.x && mx <= tab_log_btn.x + tab_log_btn.w) current_tab = TAB_LOG;
                }

                if (my >= 70 && my <= 130) {
                    if (mx >= btn_start.x && mx <= btn_start.x + btn_start.w) { auto_run = true; log_scroll_offset = 0; }
                    if (mx >= btn_stop.x && mx <= btn_stop.x + btn_stop.w) { auto_run = false; }
                    if (mx >= btn_step.x && mx <= btn_step.x + btn_step.w) { 
                        auto_run = false; log_scroll_offset = 0; 
                        if (execute_single_cycle()) gui_cycle_count++; // Increment cycle
                    }
                    
                    if (mx >= btn_reset.x && mx <= btn_reset.x + btn_reset.w) { 
                        auto_run = false; init_memory(); init_register_file(); 
                        FE = NULL; DE = NULL; EX = NULL; 
                        register_last_written_to = -1; value_last_written = 0;
                        log_count = 0; log_scroll_offset = 0; gui_cycle_count = 0; // Reset cycle
                        
                        int r_res = parse_assembly_file("test_program.asm");
                        if (r_res <= 0) r_res = parse_assembly_file("./test_program.asm");
                        if (r_res <= 0) r_res = parse_assembly_file("src/test_program.asm");
                        if(r_res > 0) { program_loaded = true; gui_log(">> SYSTEM RESET. Loaded program.\n"); }
                        else { program_loaded = false; gui_log(">> RESET ERROR: Cannot find test_program.asm\n"); }
                    }
                    if (mx >= btn_fast.x && mx <= btn_fast.x + btn_fast.w) { run_speed_ms = 50; }
                    if (mx >= btn_slow.x && mx <= btn_slow.x + btn_slow.w) { run_speed_ms = 500; }
                }
            }
        }

        if (auto_run && program_loaded) {
            Uint32 current_time = SDL_GetTicks();
            if (current_time - last_tick_time >= (Uint32)run_speed_ms) {
                if (!execute_single_cycle()) { auto_run = false; gui_log("\n>> Program Finished.\n"); }
                else { gui_cycle_count++; } // Increment cycle
                last_tick_time = current_time; log_scroll_offset = 0; 
            }
        }

        SDL_SetRenderDrawColor(ren, C_BG.r, C_BG.g, C_BG.b, C_BG.a);
        SDL_RenderClear(ren); 

        draw_button(ren, f_reg, tab_main_btn, "Main", C_PANEL, C_TEXT, (current_tab == TAB_MAIN));
        draw_button(ren, f_reg, tab_reg_btn, "Register File", C_PANEL, C_TEXT, (current_tab == TAB_REGISTER));
        draw_button(ren, f_reg, tab_mem_btn, "Memory", C_PANEL, C_TEXT, (current_tab == TAB_MEMORY));
        draw_button(ren, f_reg, tab_log_btn, "GUI Log", C_PANEL, C_TEXT, (current_tab == TAB_LOG));

        fill_rect(ren, cp_panel, C_PANEL); stroke_rect(ren, cp_panel, C_ACCENT);
        draw_text(ren, f_bold, cp_panel.x + 20, cp_panel.y + 15, C_ACCENT, "Controls:");
        
        draw_button(ren, f_reg, btn_start, "Start", C_BG, C_TEXT, auto_run); 
        draw_button(ren, f_reg, btn_stop, "Stop", C_BG, C_TEXT, !auto_run);
        draw_button(ren, f_reg, btn_step, "Step", C_BG, C_TEXT, false); 
        draw_button(ren, f_reg, btn_reset, "Reset", C_BG, C_TEXT, false);
        draw_button(ren, f_reg, btn_fast, "Fast", (run_speed_ms == 50) ? C_GREEN : C_BG, (run_speed_ms == 50) ? C_BG : C_TEXT, false);
        draw_button(ren, f_reg, btn_slow, "Slow", (run_speed_ms == 500) ? C_YELLOW : C_BG, (run_speed_ms == 500) ? C_BG : C_TEXT, false);
        
        char status_str[64]; snprintf(status_str, sizeof(status_str), "Status: %s", auto_run ? "RUNNING" : "PAUSED");
        draw_text(ren, f_bold, 850, cp_panel.y + 15, auto_run ? C_GREEN : C_YELLOW, status_str);

        switch(current_tab) {
            case TAB_MAIN: {
                SDL_Rect pc_box   = {20,  310, 90,  80};  
                SDL_Rect imem_box = {140, 280, 150, 140}; 
                SDL_Rect dec_box  = {320, 240, 200, 220}; 
                SDL_Rect reg_box  = {550, 240, 200, 220}; 
                SDL_Rect alu_box  = {780, 240, 170, 220}; 
                SDL_Rect dmem_box = {980, 250, 180, 200}; 

                fill_rect(ren, pc_box, C_PANEL);   stroke_rect(ren, pc_box, C_ACCENT);
                fill_rect(ren, imem_box, C_PANEL); stroke_rect(ren, imem_box, C_ACCENT);
                fill_rect(ren, dec_box, C_PANEL);  stroke_rect(ren, dec_box, C_ACCENT);
                fill_rect(ren, reg_box, C_PANEL);  stroke_rect(ren, reg_box, C_ACCENT);
                fill_rect(ren, alu_box, C_PANEL);  stroke_rect(ren, alu_box, C_ACCENT);
                fill_rect(ren, dmem_box, C_PANEL); stroke_rect(ren, dmem_box, C_ACCENT);

                SDL_SetRenderDrawColor(ren, C_TEXT.r, C_TEXT.g, C_TEXT.b, C_TEXT.a);

                draw_arrow_right(ren, pc_box.x + pc_box.w, 350, 30, C_TEXT); 
                draw_arrow_right(ren, imem_box.x + imem_box.w, 350, 30, C_TEXT); 
                draw_arrow_right(ren, dec_box.x + dec_box.w, 300, 30, C_TEXT); 
                draw_arrow_right(ren, dec_box.x + dec_box.w, 400, 30, C_TEXT); 
                draw_arrow_right(ren, reg_box.x + reg_box.w, 300, 30, C_TEXT); 
                draw_arrow_right(ren, reg_box.x + reg_box.w, 400, 30, C_TEXT); 
                draw_arrow_right(ren, alu_box.x + alu_box.w, 350, 30, C_TEXT); 

                int wb_y = 520;
                SDL_RenderDrawLine(ren, dmem_box.x + dmem_box.w, 350, dmem_box.x + dmem_box.w + 20, 350); 
                SDL_RenderDrawLine(ren, dmem_box.x + dmem_box.w + 20, 350, dmem_box.x + dmem_box.w + 20, wb_y); 
                SDL_RenderDrawLine(ren, dmem_box.x + dmem_box.w + 20, wb_y, reg_box.x + 95, wb_y); 
                draw_arrow_up(ren, reg_box.x + 95, wb_y, 60, C_TEXT); 

                draw_text(ren, f_bold, pc_box.x + 10, pc_box.y - 30, C_PINK, "PC");
                char pc_val[16]; snprintf(pc_val, sizeof(pc_val), "%d", rf->PC);
                draw_text(ren, f_reg, pc_box.x + 20, pc_box.y + 30, C_MINT, pc_val); 

                draw_text(ren, f_bold, imem_box.x + 5, imem_box.y - 50, C_PINK, "Instruction");
                draw_text(ren, f_bold, imem_box.x + 5, imem_box.y - 25, C_PINK, "Memory");
                draw_text(ren, f_reg, imem_box.x + 10, imem_box.y + 20, C_PINK, "Instruction:");
                if (FE) { char bin[17]; to_bin_str(FE->instruction, bin); draw_text(ren, f_sml, imem_box.x + 5, imem_box.y + 60, C_MINT, bin); } 
                else { draw_text(ren, f_reg, imem_box.x + 10, imem_box.y + 60, C_MINT, "EMPTY"); }
                
                draw_text(ren, f_bold, dec_box.x + 10, dec_box.y - 30, C_PINK, "Decoder");
                draw_text(ren, f_reg, dec_box.x + 10, dec_box.y + 20, C_PINK, "Opcode:");
                draw_text(ren, f_reg, dec_box.x + 10, dec_box.y + 60, C_PINK, "1st Reg:");
                draw_text(ren, f_reg, dec_box.x + 10, dec_box.y + 100, C_PINK, "2nd Reg:");
                draw_text(ren, f_reg, dec_box.x + 10, dec_box.y + 140, C_PINK, "Imm:");
                if (DE) {
                    draw_text(ren, f_reg, dec_box.x + 100, dec_box.y + 20, C_MINT, get_operation(DE)); 
                    char r1s[16]; snprintf(r1s, sizeof(r1s), "R%d", get_register_numbergui(DE, 1)); draw_text(ren, f_reg, dec_box.x + 110, dec_box.y + 60, C_MINT, r1s); 
                    char r2s[16]; snprintf(r2s, sizeof(r2s), "R%d", get_register_numbergui(DE, 2)); draw_text(ren, f_reg, dec_box.x + 110, dec_box.y + 100, C_MINT, r2s); 
                    char imm_s[16]; snprintf(imm_s, sizeof(imm_s), "%d", get_immediate(DE)); draw_text(ren, f_reg, dec_box.x + 110, dec_box.y + 140, C_MINT, imm_s); 
                } else { draw_text(ren, f_reg, dec_box.x + 100, dec_box.y + 20, C_MINT, "EMPTY"); }

                draw_text(ren, f_bold, reg_box.x + 10, reg_box.y - 30, C_PINK, "Register File");
                draw_text(ren, f_reg, reg_box.x + 10, reg_box.y + 20, C_PINK, "Read 1:");
                draw_text(ren, f_reg, reg_box.x + 10, reg_box.y + 70, C_PINK, "Read 2:");
                draw_text(ren, f_reg, reg_box.x + 10, reg_box.y + 120, C_PINK, "WB Reg:");
                draw_text(ren, f_reg, reg_box.x + 10, reg_box.y + 160, C_PINK, "WB Data:");
                if (DE) {
                    char r1v[32]; snprintf(r1v, sizeof(r1v), "R%d (%d)", get_register_numbergui(DE, 1), get_register_valuegui(DE, 1)); draw_text(ren, f_reg, reg_box.x + 90, reg_box.y + 20, C_MINT, r1v); 
                    char r2v[32]; snprintf(r2v, sizeof(r2v), "R%d (%d)", get_register_numbergui(DE, 2), get_register_valuegui(DE, 2)); draw_text(ren, f_reg, reg_box.x + 90, reg_box.y + 70, C_MINT, r2v); 
                }
                if (register_last_written_to != -1) {
                    char wbr[16]; snprintf(wbr, sizeof(wbr), "R%d", register_last_written_to); draw_text(ren, f_reg, reg_box.x + 110, reg_box.y + 120, C_MINT, wbr); 
                    char wbv[16]; snprintf(wbv, sizeof(wbv), "%d", value_last_written); draw_text(ren, f_reg, reg_box.x + 110, reg_box.y + 160, C_MINT, wbv); 
                }

                draw_text(ren, f_bold, alu_box.x + 10, alu_box.y - 30, C_PINK, "ALU");
                draw_text(ren, f_reg, alu_box.x + 10, alu_box.y + 20, C_PINK, "Operation:");
                draw_text(ren, f_reg, alu_box.x + 10, alu_box.y + 70, C_PINK, "Result:"); 
                draw_text(ren, f_reg, alu_box.x + 10, alu_box.y + 120, C_PINK, "SREG:");
                if (EX) { draw_text(ren, f_reg, alu_box.x + 110, alu_box.y + 20, C_MINT, get_operation(EX)); }
                char sreg_str[16]; snprintf(sreg_str, sizeof(sreg_str), "0x%02X", rf->SREG); draw_text(ren, f_reg, alu_box.x + 80, alu_box.y + 120, C_MINT, sreg_str); 

                draw_text(ren, f_bold, dmem_box.x + 10, dmem_box.y - 30, C_PINK, "Data Memory");
                draw_text(ren, f_reg, dmem_box.x + 10, dmem_box.y + 20, C_PINK, "Address:");
                draw_text(ren, f_reg, dmem_box.x + 100, dmem_box.y + 20, C_MINT, "---"); 
                draw_text(ren, f_reg, dmem_box.x + 10, dmem_box.y + 70, C_PINK, "Write:");
                draw_text(ren, f_reg, dmem_box.x + 100, dmem_box.y + 70, C_MINT, "---"); 
                draw_text(ren, f_reg, dmem_box.x + 10, dmem_box.y + 120, C_PINK, "Read:");
                draw_text(ren, f_reg, dmem_box.x + 100, dmem_box.y + 120, C_MINT, "---"); 
                break;
            }
            case TAB_REGISTER: draw_text(ren, f_bold, 50, 150, C_ACCENT, "Register File View"); break;
            case TAB_MEMORY: draw_text(ren, f_bold, 50, 150, C_ACCENT, "Memory View"); break;

            case TAB_LOG: {
                fill_rect(ren, term_rect, C_PANEL); stroke_rect(ren, term_rect, C_ACCENT);
                
                int max_visible_lines = 24; // Shorter terminal
                int max_scroll = log_count > max_visible_lines ? log_count - max_visible_lines : 0;
                if (log_scroll_offset > max_scroll) log_scroll_offset = max_scroll;
                int start_idx = max_scroll - log_scroll_offset;
                if (start_idx < 0) start_idx = 0;

                for (int i = 0; i < max_visible_lines && start_idx + i < log_count; i++) {
                    draw_text(ren, f_sml, term_rect.x + 10, term_rect.y + 10 + (i * 20), C_TEXT, log_buffer[start_idx + i]);
                }
                if (log_scroll_offset > 0) draw_text(ren, f_sml, term_rect.x + term_rect.w - 120, term_rect.y + 10, C_YELLOW, "[SCROLLED UP]");

                // --- NEW: BOTTOM DASHBOARD (Pipeline & System Info) ---
                SDL_Rect pipe_status_box = {50, 670, 540, 90};
                SDL_Rect info_status_box = {610, 670, 540, 90};

                fill_rect(ren, pipe_status_box, C_PANEL); stroke_rect(ren, pipe_status_box, C_ACCENT);
                fill_rect(ren, info_status_box, C_PANEL); stroke_rect(ren, info_status_box, C_ACCENT);

                // Box 1: Pipeline Status
                draw_text(ren, f_bold, pipe_status_box.x + 10, pipe_status_box.y + 10, C_PINK, "Pipeline State:");
                
                char fe_s[64] = "FE: EMPTY"; char de_s[64] = "DE: EMPTY"; char ex_s[64] = "EX: EMPTY";
                if (FE) snprintf(fe_s, sizeof(fe_s), "FE: %s", safe_peek_opcode(FE->instruction));
                if (DE) snprintf(de_s, sizeof(de_s), "DE: %s", get_operation(DE));
                if (EX) snprintf(ex_s, sizeof(ex_s), "EX: %s", get_operation(EX));

                draw_text(ren, f_reg, pipe_status_box.x + 10, pipe_status_box.y + 45, C_MINT, fe_s);
                draw_text(ren, f_reg, pipe_status_box.x + 190, pipe_status_box.y + 45, C_MINT, de_s);
                draw_text(ren, f_reg, pipe_status_box.x + 370, pipe_status_box.y + 45, C_MINT, ex_s);

                // Box 2: System Info
                draw_text(ren, f_bold, info_status_box.x + 10, info_status_box.y + 10, C_PINK, "System Info:");
                
                char cycle_s[32]; snprintf(cycle_s, sizeof(cycle_s), "Clock Cycle: %d", gui_cycle_count);
                draw_text(ren, f_bold, info_status_box.x + 10, info_status_box.y + 45, C_YELLOW, cycle_s);

                char last_log_s[128] = "Log: Idle";
                if (log_count > 0) snprintf(last_log_s, sizeof(last_log_s), "Log: %s", log_buffer[log_count - 1]);
                
                // Truncate string slightly if it's too long to fit in the right box
                if (strlen(last_log_s) > 40) { last_log_s[40] = '.'; last_log_s[41] = '.'; last_log_s[42] = '.'; last_log_s[43] = '\0'; }
                draw_text(ren, f_sml, info_status_box.x + 190, info_status_box.y + 50, C_TEXT, last_log_s);
                break;
            }
        }

        SDL_RenderPresent(ren); SDL_Delay(16); 
    }
    
    TTF_CloseFont(f_sml); TTF_CloseFont(f_reg); TTF_CloseFont(f_bold);
    SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); SDL_Quit(); 
    return 0;
}