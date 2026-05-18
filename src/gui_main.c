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
SDL_Color C_PINK    = {255, 105, 180, 255}; // Hot Pink (Constants)
SDL_Color C_MINT    = {166, 227, 161, 255}; // Mint Green (Variables)

#define MAX_LOG_LINES 5000
static char log_buffer[MAX_LOG_LINES][128]; 
static int log_count = 0;
static int log_scroll_offset = 0; 

typedef enum { TAB_MAIN, TAB_REGISTER, TAB_MEMORY, TAB_LOG } AppTab;

// --- Helper Functions ---
void to_bin_str(uint16_t val, char* buf) {
    for (int i = 0; i < 16; i++) {
        buf[i] = ((val >> (15 - i)) & 1) ? '1' : '0';
    }
    buf[16] = '\0';
}

void gui_log(const char *format, ...) {
    char temp[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(temp, sizeof(temp), format, args);
    va_end(args);

    char *start = temp;
    char *end;
    while ((end = strchr(start, '\n')) != NULL) {
        if (log_count >= MAX_LOG_LINES) return;
        int len = end - start;
        if (len > 127) len = 127;
        strncpy(log_buffer[log_count], start, len);
        log_buffer[log_count][len] = '\0';
        log_count++;
        start = end + 1;
    }
    if (*start != '\0' && log_count < MAX_LOG_LINES) {
        strncpy(log_buffer[log_count], start, 127);
        log_buffer[log_count][127] = '\0';
        log_count++;
    }
}

void fill_rect(SDL_Renderer *r, SDL_Rect rect, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(r, &rect);
}

void stroke_rect(SDL_Renderer *r, SDL_Rect rect, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderDrawRect(r, &rect);
}

void draw_text(SDL_Renderer *r, TTF_Font *f, int x, int y, SDL_Color c, const char *t) {
    if (!f || !t || t[0] == '\0') return;
    SDL_Surface *s = TTF_RenderUTF8_Blended(f, t, c);
    if (!s) return;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(r, s);
    SDL_Rect d = {x, y, s->w, s->h};
    SDL_RenderCopy(r, tex, NULL, &d);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(s);
}

void draw_button(SDL_Renderer *r, TTF_Font *f, SDL_Rect rect, const char *label, SDL_Color bg, SDL_Color fg, bool is_active) {
    fill_rect(r, rect, bg);
    if (is_active) stroke_rect(r, rect, C_TEXT); 
    draw_text(r, f, rect.x + 15, rect.y + 10, fg, label); 
}

// --- Arrow Geometry Helpers ---
void draw_arrow_right(SDL_Renderer *r, int x, int y, int length, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderDrawLine(r, x, y, x + length, y);
    SDL_RenderDrawLine(r, x + length, y, x + length - 10, y - 6);
    SDL_RenderDrawLine(r, x + length, y, x + length - 10, y + 6);
}
void draw_arrow_left(SDL_Renderer *r, int x, int y, int length, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderDrawLine(r, x, y, x - length, y);
    SDL_RenderDrawLine(r, x - length, y, x - length + 10, y - 6);
    SDL_RenderDrawLine(r, x - length, y, x - length + 10, y + 6);
}
void draw_arrow_down(SDL_Renderer *r, int x, int y, int length, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderDrawLine(r, x, y, x, y + length);
    SDL_RenderDrawLine(r, x, y + length, x - 6, y + length - 10);
    SDL_RenderDrawLine(r, x, y + length, x + 6, y + length - 10);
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

    SDL_Init(SDL_INIT_VIDEO);
    TTF_Init();
    SDL_Window *win = SDL_CreateWindow("CPU Pipeline Simulator", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1200, 800, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    
    TTF_Font *f_sml = TTF_OpenFont("assets/font.ttf", 14);
    TTF_Font *f_reg = TTF_OpenFont("assets/font.ttf", 18);
    TTF_Font *f_bold = TTF_OpenFont("assets/font.ttf", 24);

    bool running = true;
    bool program_loaded = false;
    AppTab current_tab = TAB_MAIN; 

    bool auto_run = false;
    int run_speed_ms = 500; 
    Uint32 last_tick_time = 0;

    SDL_Rect tab_main_btn = {50, 10, 150, 40};
    SDL_Rect tab_reg_btn  = {210, 10, 160, 40};
    SDL_Rect tab_mem_btn  = {380, 10, 150, 40};
    SDL_Rect tab_log_btn  = {540, 10, 150, 40};
    SDL_Rect term_rect = {50, 70, 780, 700};
    SDL_Rect cp_panel  = {850, 480, 320, 290};

    init_memory();
    init_register_file();
    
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
                
                if (mx >= tab_main_btn.x && mx <= tab_main_btn.x + tab_main_btn.w && my >= tab_main_btn.y && my <= tab_main_btn.y + tab_main_btn.h) current_tab = TAB_MAIN;
                else if (mx >= tab_reg_btn.x && mx <= tab_reg_btn.x + tab_reg_btn.w && my >= tab_reg_btn.y && my <= tab_reg_btn.y + tab_reg_btn.h) current_tab = TAB_REGISTER;
                else if (mx >= tab_mem_btn.x && mx <= tab_mem_btn.x + tab_mem_btn.w && my >= tab_mem_btn.y && my <= tab_mem_btn.y + tab_mem_btn.h) current_tab = TAB_MEMORY;
                else if (mx >= tab_log_btn.x && mx <= tab_log_btn.x + tab_log_btn.w && my >= tab_log_btn.y && my <= tab_log_btn.y + tab_log_btn.h) current_tab = TAB_LOG;

                if (current_tab == TAB_LOG || current_tab == TAB_MAIN) {
                    if (mx >= cp_panel.x && mx <= cp_panel.x + cp_panel.w && my >= cp_panel.y && my <= cp_panel.y + cp_panel.h) {
                        // Quick bounds logic since rects aren't globally defined in this scope
                        if(my >= 560 && my <= 600) { if(mx <= 990) { auto_run = true; log_scroll_offset = 0; } else { auto_run = false; } }
                        if(my >= 620 && my <= 660) { 
                            if(mx <= 990) { auto_run = false; log_scroll_offset = 0; execute_single_cycle(); } 
                            else { auto_run = false; init_memory(); init_register_file(); FE = NULL; DE = NULL; EX = NULL; log_count = 0; log_scroll_offset = 0; parse_assembly_file("test_program.asm"); }
                        }
                        if(my >= 680 && my <= 720) { if(mx <= 990) run_speed_ms = 50; else run_speed_ms = 500; }
                    }
                }
            }
        }

        if (auto_run && program_loaded) {
            Uint32 current_time = SDL_GetTicks();
            if (current_time - last_tick_time >= (Uint32)run_speed_ms) {
                if (!execute_single_cycle()) { auto_run = false; gui_log("\n>> Program Finished.\n"); }
                last_tick_time = current_time;
                log_scroll_offset = 0; 
            }
        }

        SDL_SetRenderDrawColor(ren, C_BG.r, C_BG.g, C_BG.b, C_BG.a);
        SDL_RenderClear(ren); 

        draw_button(ren, f_reg, tab_main_btn, "Main", C_PANEL, C_TEXT, (current_tab == TAB_MAIN));
        draw_button(ren, f_reg, tab_reg_btn, "Register File", C_PANEL, C_TEXT, (current_tab == TAB_REGISTER));
        draw_button(ren, f_reg, tab_mem_btn, "Memory", C_PANEL, C_TEXT, (current_tab == TAB_MEMORY));
        draw_button(ren, f_reg, tab_log_btn, "GUI Log", C_PANEL, C_TEXT, (current_tab == TAB_LOG));

        switch(current_tab) {
            case TAB_MAIN: {
                // ==========================================
                // 6-STAGE HORIZONTAL PIPELINE BOXES
                // ==========================================
                SDL_Rect pc_box   = {40,  320, 60,  60};
                SDL_Rect imem_box = {140, 250, 160, 200};
                SDL_Rect dec_box  = {340, 250, 140, 200};
                SDL_Rect reg_box  = {520, 250, 160, 200};
                SDL_Rect alu_box  = {720, 250, 120, 200};
                SDL_Rect dmem_box = {880, 250, 160, 200};

                // Draw Panel Backgrounds
                fill_rect(ren, pc_box, C_PANEL);   stroke_rect(ren, pc_box, C_ACCENT);
                fill_rect(ren, imem_box, C_PANEL); stroke_rect(ren, imem_box, C_ACCENT);
                fill_rect(ren, dec_box, C_PANEL);  stroke_rect(ren, dec_box, C_ACCENT);
                fill_rect(ren, reg_box, C_PANEL);  stroke_rect(ren, reg_box, C_ACCENT);
                fill_rect(ren, alu_box, C_PANEL);  stroke_rect(ren, alu_box, C_ACCENT);
                fill_rect(ren, dmem_box, C_PANEL); stroke_rect(ren, dmem_box, C_ACCENT);

                // ==========================================
                // DRAWING ARROWS (Left to Right Flow)
                // ==========================================
                SDL_SetRenderDrawColor(ren, C_TEXT.r, C_TEXT.g, C_TEXT.b, C_TEXT.a);

                // PC -> Inst Mem
                draw_arrow_right(ren, pc_box.x + pc_box.w, 350, 40, C_TEXT); 
                // Inst Mem -> Decoder
                draw_arrow_right(ren, imem_box.x + imem_box.w, 350, 40, C_TEXT); 
                
                // Decoder -> Registers (Two paths for operands)
                draw_arrow_right(ren, dec_box.x + dec_box.w, 300, 40, C_TEXT); // Rs
                draw_arrow_right(ren, dec_box.x + dec_box.w, 400, 40, C_TEXT); // Rt/Imm
                
                // Registers -> ALU (Two paths for operands)
                draw_arrow_right(ren, reg_box.x + reg_box.w, 300, 40, C_TEXT); // Read Data 1
                draw_arrow_right(ren, reg_box.x + reg_box.w, 400, 40, C_TEXT); // Read Data 2
                
                // ALU -> Data Mem
                draw_arrow_right(ren, alu_box.x + alu_box.w, 350, 40, C_TEXT); 

                // Data Mem -> Writeback Loop (Underneath everything)
                int wb_y = 520;
                SDL_RenderDrawLine(ren, dmem_box.x + dmem_box.w, 350, dmem_box.x + dmem_box.w + 30, 350); // Right out of DMem
                SDL_RenderDrawLine(ren, dmem_box.x + dmem_box.w + 30, 350, dmem_box.x + dmem_box.w + 30, wb_y); // Down below boxes
                SDL_RenderDrawLine(ren, dmem_box.x + dmem_box.w + 30, wb_y, reg_box.x + 80, wb_y); // Left all the way under Reg File
                draw_arrow_up(ren, reg_box.x + 80, wb_y, 70, C_TEXT); // Up into Register File WB Port

                // ==========================================
                // STATIC TEXT (Hot Pink) & DATA (Mint Green)
                // ==========================================
                // 1. PC
                draw_text(ren, f_bold, pc_box.x + 10, pc_box.y - 30, C_PINK, "PC");
                //draw_text(ren, f_reg, pc_box.x + 10, pc_box.y + 20, C_MINT, "0x00"); gemini

                // 2. Instruction Memory
                draw_text(ren, f_bold, imem_box.x + 10, imem_box.y - 30, C_PINK, "Instruction\nMemory");
                draw_text(ren, f_reg, imem_box.x + 10, imem_box.y + 20, C_PINK, "Instruction:");
                //draw_text(ren, f_sml, imem_box.x + 10, imem_box.y + 50, C_MINT, "0000000000000000"); gemini
                
                // 3. Decoder
                draw_text(ren, f_bold, dec_box.x + 10, dec_box.y - 30, C_PINK, "Decoder");
                draw_text(ren, f_reg, dec_box.x + 10, dec_box.y + 20, C_PINK, "Opcode:");
                //draw_text(ren, f_reg, dec_box.x + 50, dec_box.y + 20, C_MINT, "ADD");  gemini
                draw_text(ren, f_reg, dec_box.x + 10, dec_box.y + 60, C_PINK, "1st Register:");
                //draw_text(ren, f_reg, dec_box.x + 50, dec_box.y + 60, C_MINT, "R1"); gemini
                draw_text(ren, f_reg, dec_box.x + 10, dec_box.y + 100, C_PINK, "2nd Register:");
                //draw_text(ren, f_reg, dec_box.x + 50, dec_box.y + 100, C_MINT, "R2"); gemini
                draw_text(ren, f_reg, dec_box.x + 10, dec_box.y + 140, C_PINK, "Immediate:");
                //draw_text(ren, f_reg, dec_box.x + 50, dec_box.y + 140, C_MINT, "15"); gemini

                // 4. Register File
                draw_text(ren, f_bold, reg_box.x + 10, reg_box.y - 30, C_PINK, "Register File");
                draw_text(ren, f_reg, reg_box.x + 10, reg_box.y + 20, C_PINK, "1st Register:");
                //draw_text(ren, f_reg, reg_box.x + 80, reg_box.y + 20, C_MINT, "R1 (10)"); gemini
                draw_text(ren, f_reg, reg_box.x + 10, reg_box.y + 70, C_PINK, "2nd Register:");
                //draw_text(ren, f_reg, reg_box.x + 80, reg_box.y + 70, C_MINT, "R2 (5)"); gemini
                draw_text(ren, f_reg, reg_box.x + 10, reg_box.y + 120, C_PINK, "WB Register:");
                //draw_text(ren, f_reg, reg_box.x + 80, reg_box.y + 120, C_MINT, "R3"); gemini
                draw_text(ren, f_reg, reg_box.x + 10, reg_box.y + 160, C_PINK, "WB Data:");
                //draw_text(ren, f_reg, reg_box.x + 80, reg_box.y + 160, C_MINT, "15"); gemini

                // 5. ALU
                draw_text(ren, f_bold, alu_box.x + 10, alu_box.y - 30, C_PINK, "ALU");
                draw_text(ren, f_reg, alu_box.x + 10, alu_box.y + 20, C_PINK, "Operation:");
                //draw_text(ren, f_reg, alu_box.x + 50, alu_box.y + 20, C_MINT, "+"); gemini
                draw_text(ren, f_reg, alu_box.x + 10, alu_box.y + 70, C_PINK, "Result:");
                //draw_text(ren, f_reg, alu_box.x + 50, alu_box.y + 70, C_MINT, "15"); gemini
                draw_text(ren, f_reg, alu_box.x + 10, alu_box.y + 120, C_PINK, "SREG:");
                //draw_text(ren, f_reg, alu_box.x + 60, alu_box.y + 120, C_MINT, "0"); gemini

                // 6. Data Memory
                draw_text(ren, f_bold, dmem_box.x + 10, dmem_box.y - 30, C_PINK, "Data Memory");
                draw_text(ren, f_reg, dmem_box.x + 10, dmem_box.y + 20, C_PINK, "Address:");
                //draw_text(ren, f_reg, dmem_box.x + 70, dmem_box.y + 20, C_MINT, "15"); gemini
                draw_text(ren, f_reg, dmem_box.x + 10, dmem_box.y + 70, C_PINK, "Write:");
                //draw_text(ren, f_reg, dmem_box.x + 70, dmem_box.y + 70, C_MINT, "0"); gemini
                draw_text(ren, f_reg, dmem_box.x + 10, dmem_box.y + 120, C_PINK, "Read:");
                //draw_text(ren, f_reg, dmem_box.x + 70, dmem_box.y + 120, C_MINT, "0"); gemini
                break;
            }
            case TAB_REGISTER: draw_text(ren, f_bold, 50, 130, C_ACCENT, "Register File View"); break;
            case TAB_MEMORY: draw_text(ren, f_bold, 50, 130, C_ACCENT, "Memory View"); break;

            case TAB_LOG: {
                SDL_Rect term_rect = {50, 70, 780, 700};
                fill_rect(ren, term_rect, C_PANEL);
                stroke_rect(ren, term_rect, C_ACCENT);
                
                int max_visible_lines = 33;
                int max_scroll = log_count > max_visible_lines ? log_count - max_visible_lines : 0;
                if (log_scroll_offset > max_scroll) log_scroll_offset = max_scroll;
                int start_idx = max_scroll - log_scroll_offset;
                if (start_idx < 0) start_idx = 0;

                for (int i = 0; i < max_visible_lines && start_idx + i < log_count; i++) {
                    draw_text(ren, f_sml, term_rect.x + 10, term_rect.y + 10 + (i * 20), C_TEXT, log_buffer[start_idx + i]);
                }
                if (log_scroll_offset > 0) draw_text(ren, f_sml, term_rect.x + term_rect.w - 120, term_rect.y + 10, C_YELLOW, "[SCROLLED UP]");

                SDL_Rect btn_start = {870, 560, 120, 40}; SDL_Rect btn_stop  = {1030, 560, 120, 40};
                SDL_Rect btn_step  = {870, 620, 120, 40}; SDL_Rect btn_reset = {1030, 620, 120, 40};
                SDL_Rect btn_fast  = {870, 680, 120, 40}; SDL_Rect btn_slow  = {1030, 680, 120, 40};
                fill_rect(ren, cp_panel, C_PANEL); stroke_rect(ren, cp_panel, C_ACCENT);
                draw_text(ren, f_bold, cp_panel.x + 20, cp_panel.y + 10, C_ACCENT, "Control Panel");
                char status_str[64]; snprintf(status_str, sizeof(status_str), "Status: %s", auto_run ? "RUNNING" : "PAUSED");
                draw_text(ren, f_reg, cp_panel.x + 20, cp_panel.y + 45, auto_run ? C_GREEN : C_YELLOW, status_str);
                draw_button(ren, f_reg, btn_start, "Start", C_BG, C_TEXT, auto_run); draw_button(ren, f_reg, btn_stop, "Stop", C_BG, C_TEXT, !auto_run);
                draw_button(ren, f_reg, btn_step, "Step", C_BG, C_TEXT, false); draw_button(ren, f_reg, btn_reset, "Reset", C_BG, C_TEXT, false);
                draw_button(ren, f_reg, btn_fast, "Fast", (run_speed_ms == 50) ? C_GREEN : C_BG, (run_speed_ms == 50) ? C_BG : C_TEXT, false);
                draw_button(ren, f_reg, btn_slow, "Slow", (run_speed_ms == 500) ? C_YELLOW : C_BG, (run_speed_ms == 500) ? C_BG : C_TEXT, false);
                break;
            }
        }

        SDL_RenderPresent(ren);
        SDL_Delay(16); 
    }
    
    TTF_CloseFont(f_sml); TTF_CloseFont(f_reg); TTF_CloseFont(f_bold);
    SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); SDL_Quit(); 
    return 0;
}