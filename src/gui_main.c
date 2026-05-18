// ============================================================
//  CPU Pipeline Simulator — GUI Main
//  Rewritten: Perfect Pipeline Synchronization & UI fixes
// ============================================================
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

// ============================================================
//  CATPPUCCIN MOCHA PALETTE
// ============================================================
#define C(r,g,b) ((SDL_Color){r,g,b,255})
static SDL_Color C_BASE    ;   
static SDL_Color C_MANTLE  ;   
static SDL_Color C_CRUST   ;   
static SDL_Color C_SURFACE0;   
static SDL_Color C_SURFACE1;   
static SDL_Color C_SURFACE2;   
static SDL_Color C_OVERLAY0;   
static SDL_Color C_TEXT    ;   
static SDL_Color C_SUBTEXT ;   
static SDL_Color C_LAVENDER;   
static SDL_Color C_BLUE    ;   
static SDL_Color C_SAPPHIRE;   
static SDL_Color C_SKY     ;   
static SDL_Color C_TEAL    ;   
static SDL_Color C_GREEN   ;   
static SDL_Color C_YELLOW  ;   
static SDL_Color C_PEACH   ;   
static SDL_Color C_MAROON  ;   
static SDL_Color C_RED     ;   
static SDL_Color C_MAUVE   ;   
static SDL_Color C_PINK    ;   

void init_colors() {
    C_BASE     = C(30,  30,  46);
    C_MANTLE   = C(24,  24,  37);
    C_CRUST    = C(17,  17,  27);
    C_SURFACE0 = C(49,  50,  68);
    C_SURFACE1 = C(69,  71,  90);
    C_SURFACE2 = C(88,  91, 112);
    C_OVERLAY0 = C(108,112,134);
    C_TEXT     = C(205,214,244);
    C_SUBTEXT  = C(166,173,200);
    C_LAVENDER = C(180,190,254);
    C_BLUE     = C(137,180,250);
    C_SAPPHIRE = C(116,199,236);
    C_SKY      = C(137,220,235);
    C_TEAL     = C(148,226,213);
    C_GREEN    = C(166,227,161);
    C_YELLOW   = C(249,226,175);
    C_PEACH    = C(250,179,135);
    C_MAROON   = C(235,160,172);
    C_RED      = C(243,139,168);
    C_MAUVE    = C(203,166,247);
    C_PINK     = C(245,194,231);
}

// ============================================================
//  PIPELINE STATE TRACKING
// ============================================================
extern Instruction* FE;
extern Instruction* DE;
extern Instruction* EX;
extern int   register_last_written_to;
extern int8_t value_last_written;

int  last_mem_address  = -1;
int8_t last_mem_value  = 0;
bool last_mem_was_write = false;

int8_t last_alu_result = 0;
bool   has_alu_result  = false;

// SINGLE Snapshot to fix the shift desync!
static Instruction snapshot_EX;
static bool has_snapshot_EX = false;

// ============================================================
//  LOG SYSTEM (With Spam Filters!)
// ============================================================
#define MAX_LOG_LINES 8000
static char log_buffer[MAX_LOG_LINES][192];
static int  log_count        = 0;
static int  log_scroll_offset = 0;

void gui_log(const char *fmt, ...) {
    char tmp[1024]; va_list a;
    va_start(a, fmt); vsnprintf(tmp, sizeof(tmp), fmt, a); va_end(a);
    
    // STRICT SPAM FILTER: Drops empty logs, mem dumps, and naked 0-strings
    if (strstr(tmp, "Fetched instruction is 0") || 
        strstr(tmp, "No instruction found") ||
        strstr(tmp, "[0x") || 
        strstr(tmp, "Instruction Memory:") ||
        strstr(tmp, "Data Memory:") ||
        strncmp(tmp, "00000000", 8) == 0 ||
        strncmp(tmp, "0000000000000000", 16) == 0) 
    {
        return;
    }

    char *s = tmp, *e;
    while ((e = strchr(s, '\n')) != NULL) {
        if (log_count >= MAX_LOG_LINES) return;
        int n = (int)(e - s); if (n > 191) n = 191;
        strncpy(log_buffer[log_count], s, n);
        log_buffer[log_count][n] = '\0';
        log_count++; s = e + 1;
    }
    if (*s && log_count < MAX_LOG_LINES) {
        strncpy(log_buffer[log_count], s, 191);
        log_buffer[log_count][191] = '\0';
        log_count++;
    }
}

// ============================================================
//  HELPERS
// ============================================================
static const char* opcode_name(uint8_t op) {
    switch(op) {
        case 0:  return "ADD";  case 1:  return "SUB";
        case 2:  return "MUL";  case 3:  return "MOVI";
        case 4:  return "BEQZ"; case 5:  return "ANDI";
        case 6:  return "EOR";  case 7:  return "BR";
        case 8:  return "SLC";  case 9:  return "SRC";
        case 10: return "LDR";  case 11: return "STR";
        case 15: return "HALT"; 
        default: return "???";
    }
}
static const char* get_op(Instruction* i) { return i ? opcode_name(i->opcode) : "EMPTY"; }
static const char* peek_op(uint16_t raw)  { return opcode_name((raw >> 12) & 0xF); }

typedef enum { TAB_MAIN, TAB_REGISTER, TAB_MEMORY, TAB_LOG } AppTab;

// ============================================================
//  SDL DRAWING PRIMITIVES
// ============================================================
static SDL_Renderer *G_ren;

void fill_rect(SDL_Rect r, SDL_Color c) {
    SDL_SetRenderDrawColor(G_ren, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(G_ren, &r);
}
void stroke_rect(SDL_Rect r, SDL_Color c, int w) {
    SDL_SetRenderDrawColor(G_ren, c.r, c.g, c.b, c.a);
    for (int i = 0; i < w; i++) {
        SDL_Rect rb = {r.x+i, r.y+i, r.w-2*i, r.h-2*i};
        SDL_RenderDrawRect(G_ren, &rb);
    }
}
void draw_line(int x1,int y1,int x2,int y2, SDL_Color c) {
    SDL_SetRenderDrawColor(G_ren, c.r, c.g, c.b, c.a);
    SDL_RenderDrawLine(G_ren, x1, y1, x2, y2);
}

static TTF_Font *f_sm, *f_md, *f_lg;
void draw_text(int x, int y, SDL_Color c, TTF_Font *f, const char *t) {
    if (!f || !t || !t[0]) return;
    SDL_Surface *s = TTF_RenderUTF8_Blended(f, t, c); if (!s) return;
    SDL_Texture *tx = SDL_CreateTextureFromSurface(G_ren, s);
    SDL_Rect d = {x, y, s->w, s->h};
    SDL_RenderCopy(G_ren, tx, NULL, &d);
    SDL_DestroyTexture(tx); SDL_FreeSurface(s);
}
int text_w(TTF_Font *f, const char *t) { int w=0; if(f&&t) TTF_SizeUTF8(f,t,&w,NULL); return w; }

void draw_panel(int x, int y, int w, int h, SDL_Color fill, SDL_Color border, int bw) {
    SDL_Rect r = {x, y, w, h};
    fill_rect(r, fill);
    stroke_rect(r, border, bw);
}

void draw_text_center(SDL_Rect box, SDL_Color c, TTF_Font *f, const char *t) {
    int tw = text_w(f, t);
    int th = TTF_FontHeight(f);
    draw_text(box.x + (box.w - tw)/2, box.y + (box.h - th)/2, c, f, t);
}

void arrow_right(int x, int y, int len, SDL_Color c) {
    draw_line(x, y, x+len, y, c);
    draw_line(x+len, y, x+len-8, y-5, c);
    draw_line(x+len, y, x+len-8, y+5, c);
}
void draw_arrow_up(SDL_Renderer *r, int x, int y, int length, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderDrawLine(r, x, y, x, y - length);
    SDL_RenderDrawLine(r, x, y - length, x - 6, y - length + 10);
    SDL_RenderDrawLine(r, x, y - length, x + 6, y - length + 10);
}

void to_bin_str(uint16_t val, char* buf) {
    for (int i = 0; i < 16; i++) {
        buf[i] = ((val >> (15 - i)) & 1) ? '1' : '0';
    }
    buf[16] = '\0';
}

// ============================================================
//  BUTTON
// ============================================================
bool point_in_rect(int px, int py, SDL_Rect r) {
    return px >= r.x && px < r.x+r.w && py >= r.y && py < r.y+r.h;
}
void draw_btn(SDL_Rect r, const char *lbl, SDL_Color bg, SDL_Color fg, bool active, bool hover) {
    SDL_Color actual_bg = bg;
    if (active) { actual_bg.r = (actual_bg.r + 40 > 255) ? 255 : actual_bg.r + 40;
                  actual_bg.g = (actual_bg.g + 40 > 255) ? 255 : actual_bg.g + 40;
                  actual_bg.b = (actual_bg.b + 40 > 255) ? 255 : actual_bg.b + 40; }
    if (hover && !active) { actual_bg = C_SURFACE1; }
    draw_panel(r.x, r.y, r.w, r.h, actual_bg, active ? fg : C_SURFACE2, active ? 2 : 1);
    draw_text_center(r, fg, f_md, lbl);
}

// ============================================================
//  REGISTER FILE TAB
// ============================================================
void draw_registers_tab(int reg_scroll) {
    draw_text(50, 155, C_MAUVE, f_lg, "Register File");

    int sx = 50, sy = 190;
    draw_panel(sx, sy, 300, 80, C_SURFACE0, C_SURFACE1, 1);
    draw_text(sx+10, sy+8, C_LAVENDER, f_md, "SREG (Status Register)");
    const char* flag_names[] = {"C","V","N","S","Z"};
    int flag_bits[] = {4,3,2,1,0};
    for (int i = 0; i < 5; i++) {
        int bit = (rf->SREG >> flag_bits[i]) & 1;
        SDL_Color fc = bit ? C_GREEN : C_SURFACE2;
        char buf[16]; snprintf(buf, sizeof(buf), "%s:%d", flag_names[i], bit);
        draw_text(sx + 10 + i*56, sy + 46, fc, f_sm, buf);
    }

    draw_panel(sx+310, sy, 140, 80, C_SURFACE0, C_SURFACE1, 1);
    draw_text(sx+320, sy+8, C_LAVENDER, f_md, "PC");
    char pc_buf[16]; snprintf(pc_buf, sizeof(pc_buf), "%d", rf->PC);
    draw_text(sx+320, sy+42, C_BLUE, f_lg, pc_buf);

    int gx = 25, gy = 310; // Shifted left to 25 and pushed down to 310
    draw_text(gx, gy - 24, C_LAVENDER, f_md, "General-Purpose Registers (R0–R63)");
    int cols = 8, cw = 140, ch = 38, gap = 4; // Slightly narrower columns (140) to fit all 8 perfectly
    for (int i = 0; i < 64; i++) {
        int col = i % cols, row = i / cols;
        int rx = gx + col*(cw+gap), ry = gy + row*(ch+gap) - reg_scroll;
        if (ry + ch < 150 || ry > 790) continue;
        bool written = (register_last_written_to == i);
        SDL_Color bg = written ? C_SURFACE1 : C_MANTLE;
        SDL_Color bc = written ? C_GREEN    : C_SURFACE1;
        draw_panel(rx, ry, cw, ch, bg, bc, written ? 2 : 1);
        char lbl[8]; snprintf(lbl, sizeof(lbl), "R%-2d", i);
        draw_text(rx+6, ry+10, C_SUBTEXT, f_sm, lbl);
        char val[16]; snprintf(val, sizeof(val), "%d", rf->GPRS[i]);
        SDL_Color vc = (rf->GPRS[i] != 0) ? C_TEXT : C_OVERLAY0;
        int vw = text_w(f_sm, val);
        draw_text(rx + cw - vw - 6, ry+10, vc, f_sm, val);
    }
}

// ============================================================
//  MEMORY TAB
// ============================================================
void draw_memory_tab(int imem_scroll, int dmem_scroll) {
    draw_text(50, 155, C_MAUVE, f_lg, "Memory Viewer");

    int ix = 30, iy = 195, iw = 560, ih = 570;
    draw_panel(ix, iy, iw, ih, C_MANTLE, C_SURFACE1, 1);
    draw_text(ix+10, iy+8, C_SAPPHIRE, f_md, "Instruction Memory (1024 × 16-bit)");

    draw_text(ix+10,  iy+30, C_OVERLAY0, f_sm, "ADDR");
    draw_text(ix+70,  iy+30, C_OVERLAY0, f_sm, "HEX");
    draw_text(ix+130, iy+30, C_OVERLAY0, f_sm, "BINARY");
    draw_text(ix+300, iy+30, C_OVERLAY0, f_sm, "OP");
    draw_text(ix+360, iy+30, C_OVERLAY0, f_sm, "R1  R2/IMM");

    int row_h = 18, max_rows = (ih - 50) / row_h;
    int start = imem_scroll;
    if (start + max_rows > 1024) start = 1024 - max_rows;
    if (start < 0) start = 0;

    for (int i = 0; i < max_rows && (start+i) < 1024; i++) {
        int addr = start + i;
        uint16_t raw = mem->instruction_memory[addr];
        int row_y = iy + 50 + i * row_h;

        bool is_pc  = (addr == rf->PC);
        bool is_fe  = (FE && FE->original_pc == addr);
        bool is_de  = (EX && EX->original_pc == addr); // Mapped properly
        bool is_ex  = (has_snapshot_EX && snapshot_EX.original_pc == addr); 

        SDL_Color row_bg = (i%2==0) ? C_MANTLE : C_BASE;
        if (is_ex)  row_bg = C_SURFACE0;
        if (is_de)  row_bg = C_SURFACE0;
        if (is_fe)  row_bg = C_SURFACE0;
        if (is_pc)  row_bg = C_SURFACE1;

        SDL_Rect row_rect = {ix+1, row_y-2, iw-2, row_h};
        fill_rect(row_rect, row_bg);

        SDL_Color ac = (raw == 0) ? C_OVERLAY0 : C_TEXT;
        if (is_ex) ac = C_PEACH;
        if (is_de) ac = C_MAUVE;
        if (is_fe) ac = C_SAPPHIRE;
        if (is_pc) ac = C_BLUE;

        char addr_s[8]; snprintf(addr_s, sizeof(addr_s), "%04d", addr);
        draw_text(ix+10,  row_y, C_OVERLAY0, f_sm, addr_s);

        char hex_s[8]; snprintf(hex_s, sizeof(hex_s), "%04X", raw);
        draw_text(ix+70,  row_y, ac, f_sm, hex_s);

        char bin[20];
        for (int b = 0; b < 16; b++) bin[b] = ((raw >> (15-b)) & 1) ? '1' : '0';
        bin[16] = '\0';
        char bin_fmt[22];
        snprintf(bin_fmt, sizeof(bin_fmt), "%.4s %.6s %.6s", bin, bin+4, bin+10);
        draw_text(ix+130, row_y, ac, f_sm, bin_fmt);

        if (raw != 0) {
            draw_text(ix+300, row_y, C_YELLOW, f_sm, peek_op(raw));
            uint8_t r1 = (raw >> 6) & 0x3F, r2 = raw & 0x3F;
            int8_t imm = (int8_t)((r2 & 0x20) ? (r2 | 0xC0) : r2);
            char ops[24]; snprintf(ops, sizeof(ops), "R%d  R%d/%d", r1, r2, imm);
            draw_text(ix+360, row_y, C_SUBTEXT, f_sm, ops);
        }

        if (is_ex) draw_text(ix+iw-35, row_y, C_PEACH,    f_sm, "EX");
        else if (is_de) draw_text(ix+iw-35, row_y, C_MAUVE,    f_sm, "DE");
        else if (is_fe) draw_text(ix+iw-35, row_y, C_SAPPHIRE, f_sm, "FE");
    }

    int dx = 610, dy = 195, dw = 560, dh = 570;
    draw_panel(dx, dy, dw, dh, C_MANTLE, C_SURFACE1, 1);
    draw_text(dx+10, dy+8, C_PEACH, f_md, "Data Memory (2048 × 8-bit)");
    draw_text(dx+10,  dy+30, C_OVERLAY0, f_sm, "ADDR");
    draw_text(dx+70,  dy+30, C_OVERLAY0, f_sm, "HEX");
    draw_text(dx+120, dy+30, C_OVERLAY0, f_sm, "BIN");
    draw_text(dx+230, dy+30, C_OVERLAY0, f_sm, "DEC");

    int dmax = (dh - 50) / row_h;
    int d_start = dmem_scroll;
    if (d_start + dmax > 2048) d_start = 2048 - dmax;
    if (d_start < 0) d_start = 0;

    for (int i = 0; i < dmax && (d_start+i) < 2048; i++) {
        int addr = d_start + i; 
        int8_t val = mem->data_memory[addr];
        int row_y = dy + 50 + i * row_h;

        bool is_last = (last_mem_address == addr);
        SDL_Rect row_rect = {dx+1, row_y-2, dw-2, row_h};
        SDL_Color row_bg = (i%2==0) ? C_MANTLE : C_BASE;
        if (is_last) row_bg = C_SURFACE1;
        fill_rect(row_rect, row_bg);

        SDL_Color vc = (val != 0) ? C_TEXT : C_OVERLAY0;
        if (is_last) vc = last_mem_was_write ? C_GREEN : C_BLUE;

        char addr_s[8]; snprintf(addr_s, sizeof(addr_s), "%04d", addr);
        draw_text(dx+10, row_y, C_OVERLAY0, f_sm, addr_s);
        char hex_s[8]; snprintf(hex_s, sizeof(hex_s), "%02X", (uint8_t)val);
        draw_text(dx+70, row_y, vc, f_sm, hex_s);
        char bin8[10];
        for(int b=0;b<8;b++) bin8[b]=((val>>(7-b))&1)?'1':'0'; bin8[8]='\0';
        draw_text(dx+120, row_y, vc, f_sm, bin8);
        char dec_s[8]; snprintf(dec_s, sizeof(dec_s), "%d", val);
        draw_text(dx+230, row_y, vc, f_sm, dec_s);

        if (is_last) draw_text(dx+dw-50, row_y, last_mem_was_write ? C_GREEN : C_BLUE, f_sm,
                               last_mem_was_write ? "WR" : "RD");
    }
}

// ============================================================
//  LOG TAB
// ============================================================
void draw_log_tab() {
    draw_text(50, 155, C_MAUVE, f_lg, "Execution Log");

    SDL_Rect term = {30, 190, 1140, 570};
    draw_panel(term.x, term.y, term.w, term.h, C_MANTLE, C_SURFACE1, 1);

    int line_h    = 18;
    int max_vis   = (term.h - 20) / line_h;
    int max_scroll = log_count > max_vis ? log_count - max_vis : 0;
    if (log_scroll_offset > max_scroll) log_scroll_offset = max_scroll;
    int start = max_scroll - log_scroll_offset;
    if (start < 0) start = 0;

    for (int i = 0; i < max_vis && (start+i) < log_count; i++) {
        const char *line = log_buffer[start+i];
        SDL_Color lc = C_TEXT;
        if (strstr(line, "ERROR") || strstr(line, "error"))   lc = C_RED;
        else if (strstr(line, "WARNING") || strstr(line, "Flush")) lc = C_YELLOW;
        else if (strstr(line, "Finished") || strstr(line, "complete")) lc = C_GREEN;
        else if (strstr(line, ">>"))                           lc = C_MAUVE;
        else if (strstr(line, "Cycle"))                        lc = C_LAVENDER;
        else if (strstr(line, "Fetch") || strstr(line, "FE")) lc = C_SAPPHIRE;
        else if (strstr(line, "Decod") || strstr(line, "DE")) lc = C_MAUVE;
        else if (strstr(line, "Exec") || strstr(line, "EX"))  lc = C_PEACH;
        else if (strstr(line, "PC"))                           lc = C_BLUE;
        else if (strstr(line, "Wrote") || strstr(line, "R") ) lc = C_TEAL;
        else if (strstr(line, "HLT")) lc = C_MAROON;
        else                   lc = C_SUBTEXT;

        draw_text(term.x+10, term.y+10 + i*line_h, lc, f_sm, line);
    }

    if (log_scroll_offset > 0) {
        draw_text(term.x+term.w-180, term.y+8, C_YELLOW, f_sm, "▲ SCROLLED UP");
    }
}

// ============================================================
//  MAIN TAB  —  Pipeline Datapath Diagram
// ============================================================
void draw_main_tab(int gui_cycle_count) {
    (void)gui_cycle_count; 
    int card_y  = 160;
    int card_h  = 260;
    int card_w  = 190;
    int gap     = 18;
    int start_x = 18;

    SDL_Color stage_accents[]= {C_SAPPHIRE, C_MAUVE, C_PEACH};
    
    // MATHEMATICALLY MAPPED SYNC: 
    // FE = Fetch, EX = Decode (just decoded by backend), Snapshot = Execute
    bool stage_active[] = {FE != NULL, EX != NULL, has_snapshot_EX};

    for (int i = 0; i < 2; i++) {
        int ax = start_x + (i+1)*(card_w+gap) - gap;
        int ay = card_y + card_h/2;
        arrow_right(ax, ay, gap-4, stage_active[i] ? stage_accents[i] : C_SURFACE2);
    }

    // ---- FETCH ----
    {
        int x = start_x, y = card_y;
        bool act = FE != NULL;
        draw_panel(x, y, card_w, card_h, act ? C_SURFACE0 : C_MANTLE, act ? C_SAPPHIRE : C_SURFACE1, act ? 2 : 1);
        SDL_Rect tb = {x, y, card_w, 28};
        fill_rect(tb, act ? C_SAPPHIRE : C_SURFACE1);
        draw_text_center(tb, act ? C_BASE : C_OVERLAY0, f_md, "FETCH  FE");

        char pc_s[24]; snprintf(pc_s, sizeof(pc_s), "PC:  %d", rf->PC);
        draw_text(x+10, y+38, C_BLUE, f_sm, pc_s);

        if (act && FE->instruction != 0) {
            draw_text(x+10, y+62, C_SUBTEXT, f_sm, "Instruction:");
            char bin[18];
            for(int b=0;b<16;b++) bin[b]=((FE->instruction>>(15-b))&1)?'1':'0'; bin[16]='\0';
            char bin_f[24]; snprintf(bin_f, sizeof(bin_f), "%.4s %.4s %.4s %.4s", bin, bin+4, bin+8, bin+12);
            draw_text(x+10, y+82, C_SAPPHIRE, f_sm, bin_f);
            char op_s[24]; snprintf(op_s, sizeof(op_s), "Opcode: %s", peek_op(FE->instruction));
            draw_text(x+10, y+104, C_TEXT, f_sm, op_s);
            char opc_s[24]; snprintf(opc_s, sizeof(opc_s), "Original PC: %d", FE->original_pc);
            draw_text(x+10, y+124, C_SUBTEXT, f_sm, opc_s);
        } else {
            draw_text(x+10, y+70, C_OVERLAY0, f_sm, "[ empty ]");
        }
    }

    // ---- DECODE ----
    {
        int x = start_x + (card_w+gap), y = card_y;
        bool act = EX != NULL; // Global EX maps perfectly to the Decode card!
        Instruction* p_de = EX; 
        
        draw_panel(x, y, card_w, card_h, act ? C_SURFACE0 : C_MANTLE, act ? C_MAUVE : C_SURFACE1, act ? 2 : 1);
        SDL_Rect tb = {x, y, card_w, 28};
        fill_rect(tb, act ? C_MAUVE : C_SURFACE1);
        draw_text_center(tb, act ? C_BASE : C_OVERLAY0, f_md, "DECODE  DE");

        if (act) {
            // Uses fully populated struct fields parsed by backend
            char op_s[24]; snprintf(op_s, sizeof(op_s), "Opcode:   %s", opcode_name(p_de->opcode));
            draw_text(x+10, y+38, C_MAUVE, f_sm, op_s);

            char r1s[32]; snprintf(r1s, sizeof(r1s), "1st Operand:   R%d = %d", p_de->R1, p_de->R1_val);
            draw_text(x+10, y+62, C_TEXT, f_sm, r1s);

            uint8_t op = p_de->opcode;
            bool is_r = (op==0||op==1||op==2||op==6||op==7);
            if (is_r) {
                char r2s[32]; snprintf(r2s, sizeof(r2s), "2nd Operand:   R%d = %d", p_de->R2, p_de->R2_val);
                draw_text(x+10, y+86, C_TEXT, f_sm, r2s);
            } else {
                int8_t imm = (int8_t)((p_de->immediate & 0x20) ? (p_de->immediate | 0xC0) : p_de->immediate);
                char ims[24]; snprintf(ims, sizeof(ims), "IMM:  %d", imm);
                draw_text(x+10, y+86, C_YELLOW, f_sm, ims);
            }
            char raw_s[24]; snprintf(raw_s, sizeof(raw_s), "Raw:  0x%04X", p_de->instruction);
            draw_text(x+10, y+110, C_OVERLAY0, f_sm, raw_s);
            char opc_s[24]; snprintf(opc_s, sizeof(opc_s), "PC:   %d", p_de->original_pc);
            draw_text(x+10, y+130, C_SUBTEXT, f_sm, opc_s);
        } else {
            draw_text(x+10, y+70, C_OVERLAY0, f_sm, "[ empty ]");
        }
    }

    // ---- EXECUTE ----
    {
        int x = start_x + 2*(card_w+gap), y = card_y;
        bool act = has_snapshot_EX; 
        Instruction* p_ex = act ? &snapshot_EX : NULL; 
        
        draw_panel(x, y, card_w, card_h, act ? C_SURFACE0 : C_MANTLE, act ? C_PEACH : C_SURFACE1, act ? 2 : 1);
        SDL_Rect tb = {x, y, card_w, 28};
        fill_rect(tb, act ? C_PEACH : C_SURFACE1);
        draw_text_center(tb, act ? C_BASE : C_OVERLAY0, f_md, "EXECUTE  EX");

        if (act) {
            char op_s[24]; snprintf(op_s, sizeof(op_s), "Opcode:   %s", opcode_name(p_ex->opcode));
            draw_text(x+10, y+38, C_PEACH, f_sm, op_s);
            
            char r1s[32]; snprintf(r1s, sizeof(r1s), "1st Operand:   R%d = %d", p_ex->R1, p_ex->R1_val);
            draw_text(x+10, y+62, C_TEXT, f_sm, r1s);
            
            uint8_t op = p_ex->opcode;
            bool is_r = (op==0||op==1||op==2||op==6||op==7);
            if (is_r) {
                char r2s[32]; snprintf(r2s, sizeof(r2s), "2nd Operand:   R%d = %d", p_ex->R2, p_ex->R2_val);
                draw_text(x+10, y+86, C_TEXT, f_sm, r2s);
            }

            if (has_alu_result) {
                char res_s[24]; snprintf(res_s, sizeof(res_s), "Result:  %d", last_alu_result);
                draw_text(x+10, y+110, C_GREEN, f_sm, res_s);
            }
            char sreg_s[32]; snprintf(sreg_s, sizeof(sreg_s), "SREG: %02X", rf->SREG);
            draw_text(x+10, y+134, C_LAVENDER, f_sm, sreg_s);
            char flags[32]; snprintf(flags, sizeof(flags), "C%d V%d N%d S%d Z%d",
                (rf->SREG>>4)&1,(rf->SREG>>3)&1,(rf->SREG>>2)&1,(rf->SREG>>1)&1,(rf->SREG>>0)&1);
            draw_text(x+10, y+154, C_SUBTEXT, f_sm, flags);
        } else {
            draw_text(x+10, y+70, C_OVERLAY0, f_sm, "[ empty ]");
        }
    }

    // ======= BOTTOM INFO PANELS =======
    int bot_y = 450, bot_h = 100;

    // Pipeline state summary (Now natively printing 16-bit)
    {
        int px = 18, pw = 600;
        draw_panel(px, bot_y, pw, bot_h, C_MANTLE, C_SURFACE1, 1);
        draw_text(px+12, bot_y+8, C_LAVENDER, f_md, "Pipeline Status");

        const char* s_names[] = {"FE","DE","EX"};
        SDL_Color s_colors[]  = {C_SAPPHIRE, C_MAUVE, C_PEACH};

        char fe_bin[17] = "EMPTY"; if(FE) to_bin_str(FE->instruction, fe_bin);
        char de_bin[17] = "EMPTY"; if(EX) to_bin_str(EX->instruction, de_bin); // Mapped
        char ex_bin[17] = "EMPTY"; if(has_snapshot_EX) to_bin_str(snapshot_EX.instruction, ex_bin);

        const char* s_ops[] = { fe_bin, de_bin, ex_bin };

        for (int i = 0; i < 3; i++) {
            int bx = px + 12 + i*190, by = bot_y + 34;
            SDL_Rect br = {bx, by, 175, 50};
            SDL_Color bc = stage_active[i] ? s_colors[i] : C_SURFACE1;
            draw_panel(bx, by, 175, 50, stage_active[i] ? C_SURFACE0 : C_BASE, bc, stage_active[i]?2:1);
            
            char lbl[32]; snprintf(lbl, sizeof(lbl), "%s: %s", s_names[i], s_ops[i]);
            draw_text_center(br, stage_active[i] ? s_colors[i] : C_OVERLAY0, f_sm, lbl);
        }
    }

    // ---- LIVE EXECUTION LOG ----
    {
        int log_x = start_x + 3*(card_w+gap);
        int log_y = card_y;
        int log_w = 1200 - log_x - 18; 
        int log_h = (bot_y + bot_h) - card_y; 

        draw_panel(log_x, log_y, log_w, log_h, C_MANTLE, C_SURFACE1, 1);
        
        SDL_Rect title_bar = {log_x, log_y, log_w, 28};
        fill_rect(title_bar, C_SURFACE1);
        draw_text_center(title_bar, C_TEXT, f_md, "LIVE EXECUTION LOG");

        int line_h  = 18;
        int max_vis = (log_h - 35) / line_h;
        int start_idx = log_count > max_vis ? log_count - max_vis : 0;

        for (int i = 0; i < max_vis && (start_idx+i) < log_count; i++) {
            const char *line = log_buffer[start_idx+i];
            SDL_Color lc = C_TEXT;
            
            if (strstr(line, "ERROR") || strstr(line, "error"))   lc = C_RED;
            else if (strstr(line, "WARNING") || strstr(line, "Flush")) lc = C_YELLOW;
            else if (strstr(line, "Finished") || strstr(line, "complete")) lc = C_GREEN;
            else if (strstr(line, ">>"))                           lc = C_MAUVE;
            else if (strstr(line, "Cycle"))                        lc = C_LAVENDER;
            else if (strstr(line, "Fetch") || strstr(line, "FE")) lc = C_SAPPHIRE;
            else if (strstr(line, "Decod") || strstr(line, "DE")) lc = C_MAUVE;
            else if (strstr(line, "Exec") || strstr(line, "EX"))  lc = C_PEACH;
            else if (strstr(line, "PC"))                           lc = C_BLUE;
            else if (strstr(line, "Wrote") || strstr(line, "R") ) lc = C_TEAL;
            else if (strstr(line, "HLT")) lc = C_MAROON;
            else                          lc = C_SUBTEXT;

            draw_text(log_x + 10, log_y + 32 + i*line_h, lc, f_sm, line);
        }
    }

    // ======= REGISTER QUICK VIEW =======
    {
        int rx = 18, ry = 564, rh = 200;
        draw_panel(rx, ry, 1164, rh, C_MANTLE, C_SURFACE1, 1);
        draw_text(rx+10, ry+8, C_LAVENDER, f_md, "Register File Quick View");

        int col = 0, cols = 16, cw = 72, ch = 28, margin = 2;
        for (int i = 0; i < 64; i++) {
            int bx = rx + 10 + col*(cw+margin);
            int by = ry + 30 + (i/cols)*(ch+margin);
            bool written = (register_last_written_to == i);
            bool nonzero = (rf->GPRS[i] != 0);
            SDL_Color bc = written ? C_GREEN : (nonzero ? C_SURFACE1 : C_MANTLE);
            SDL_Color fc = written ? C_BASE  : (nonzero ? C_TEXT     : C_OVERLAY0);
            SDL_Color bg = written ? C_GREEN : (nonzero ? C_SURFACE0 : C_MANTLE);

            draw_panel(bx, by, cw, ch, bg, bc, written?2:1);
            char lbl[16]; snprintf(lbl, sizeof(lbl), "R%-2d:%d", i, rf->GPRS[i]);
            if (strlen(lbl) > 8) lbl[8] = '\0';
            draw_text(bx+3, by+6, fc, f_sm, lbl);
            col = (col+1) % cols;
        }
    }
}

// ============================================================
//  MAIN
// ============================================================
int main(int argc, char **argv) {
    (void)argc; (void)argv;
    init_colors();

    SDL_Init(SDL_INIT_VIDEO); TTF_Init();
    SDL_Window *win = SDL_CreateWindow(
        "CPU Pipeline Simulator",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1200, 800, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    G_ren = SDL_CreateRenderer(win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    f_sm   = TTF_OpenFont("assets/font.ttf", 13);
    f_md   = TTF_OpenFont("assets/font.ttf", 17);
    f_lg   = TTF_OpenFont("assets/font.ttf", 22);
    if (!f_sm || !f_md || !f_lg) {
        fprintf(stderr, "Font load failed: %s\n", TTF_GetError());
        return 1;
    }

    bool running       = true;
    bool program_loaded= false;
    AppTab current_tab = TAB_MAIN;
    bool auto_run      = false;
    int  run_speed_ms  = 300;
    Uint32 last_tick   = 0;
    int  gui_cycle_count = 0;
    
    int  reg_scroll    = 0;
    int  imem_scroll   = 0;
    int  dmem_scroll   = 0;
    bool prog_done     = false;

    SDL_Rect tab_btns[4] = {
        {10, 10, 140, 36}, {160, 10, 160, 36},
        {330, 10, 130, 36}, {470, 10, 120, 36}
    };
    const char* tab_labels[] = {"Main", "Registers", "Memory", "Log"};
    AppTab      tab_ids[]    = {TAB_MAIN, TAB_REGISTER, TAB_MEMORY, TAB_LOG};

    SDL_Rect ctrl_panel = {0, 55, 1200, 52};

    SDL_Rect btn_start = {20,  63, 100, 36};
    SDL_Rect btn_stop  = {128, 63, 100, 36};
    SDL_Rect btn_step  = {236, 63, 100, 36};
    SDL_Rect btn_reset = {344, 63, 100, 36};
    SDL_Rect btn_fast  = {480, 63, 80,  36};
    SDL_Rect btn_med   = {568, 63, 80,  36};
    SDL_Rect btn_slow  = {656, 63, 80,  36};

    init_memory(); init_register_file();
    const char* paths[] = {"test_program.txt", "./test_program.txt",
                           "src/test_program.txt", "logic/test_program.txt"};
    
    if (parse_assembly_file(paths[2]) > 0) {
        program_loaded = true;
        gui_log(">> Loaded: %s\n", paths[2]);
    }
    if (!program_loaded) gui_log(">> ERROR: test_program.txt not found.\n");

    while (running) {
        int mx_now, my_now;
        SDL_GetMouseState(&mx_now, &my_now);

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) { running = false; break; }

            if (ev.type == SDL_MOUSEWHEEL) {
                int delta = ev.wheel.y;
                if (current_tab == TAB_LOG) {
                    log_scroll_offset += delta;
                    if (log_scroll_offset < 0) log_scroll_offset = 0;
                } else if (current_tab == TAB_REGISTER) {
                    reg_scroll -= delta * 12;
                    if (reg_scroll < 0) reg_scroll = 0;
                    if (reg_scroll > 64*40) reg_scroll = 64*40;
                } else if (current_tab == TAB_MEMORY) {
                    if (mx_now < 600) { 
                        imem_scroll -= delta * 3;
                        if (imem_scroll < 0) imem_scroll = 0;
                        if (imem_scroll > 1024 - 15) imem_scroll = 1024 - 15;
                    } else {            
                        dmem_scroll -= delta * 3;
                        if (dmem_scroll < 0) dmem_scroll = 0;
                        if (dmem_scroll > 2048 - 15) dmem_scroll = 2048 - 15;
                    }
                }
            }

            if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
                int mx = ev.button.x, my = ev.button.y;

                for (int t = 0; t < 4; t++) {
                    if (point_in_rect(mx, my, tab_btns[t])) current_tab = tab_ids[t];
                }

                if (point_in_rect(mx, my, btn_start)) {
                    if (program_loaded && !prog_done) { auto_run = true; log_scroll_offset = 0; }
                }
                if (point_in_rect(mx, my, btn_stop)) { auto_run = false; }
                if (point_in_rect(mx, my, btn_step)) {
                    auto_run = false;
                    if (program_loaded && !prog_done) {
                        log_scroll_offset = 0;
                        
                        if (EX) { snapshot_EX = *EX; has_snapshot_EX = true; } else { has_snapshot_EX = false; }
                        
                        if (!execute_single_cycle()) {
                            prog_done = true;
                            gui_log("\n>> Program execution complete.\n");
                        } else { gui_cycle_count++; }
                    }
                }
                if (point_in_rect(mx, my, btn_reset)) {
                    auto_run = false; prog_done = false;
                    init_memory(); init_register_file();
                    FE = NULL; DE = NULL; EX = NULL;
                    has_snapshot_EX = false;
                    register_last_written_to = -1; value_last_written = 0;
                    last_mem_address = -1; last_alu_result = 0; has_alu_result = false;
                    log_count = 0; log_scroll_offset = 0;
                    gui_cycle_count = 0; reg_scroll = 0;
                    imem_scroll = 0; dmem_scroll = 0;
                    
                    for (int p = 0; p < 4 && !program_loaded; p++) {
                        if (parse_assembly_file(paths[p]) > 0) {
                            program_loaded = true;
                            gui_log(">> RESET: Loaded %s\n", paths[p]);
                        }
                    }
                    program_loaded = true; 
                    // for (int p = 0; p < 4; p++) {
                        if (parse_assembly_file(paths[2]) > 0) {
                            gui_log(">> RESET OK: %s\n", paths[2]); break;
                        }
                    // }
                }
                if (point_in_rect(mx, my, btn_fast)) { run_speed_ms = 50;  }
                if (point_in_rect(mx, my, btn_med))  { run_speed_ms = 300; }
                if (point_in_rect(mx, my, btn_slow)) { run_speed_ms = 800; }
            }
        }

        if (auto_run && program_loaded && !prog_done) {
            Uint32 now = SDL_GetTicks();
            if (now - last_tick >= (Uint32)run_speed_ms) {
                if (EX) { snapshot_EX = *EX; has_snapshot_EX = true; } else { has_snapshot_EX = false; }
                
                if (!execute_single_cycle()) {
                    auto_run = false; prog_done = true;
                    gui_log("\n>> Program execution complete.\n");
                } else { gui_cycle_count++; }
                last_tick = now; log_scroll_offset = 0;
            }
        }

        SDL_SetRenderDrawColor(G_ren, C_BASE.r, C_BASE.g, C_BASE.b, 255);
        SDL_RenderClear(G_ren);

        SDL_Rect top_bar = {0, 0, 1200, 52};
        fill_rect(top_bar, C_CRUST);
        SDL_SetRenderDrawColor(G_ren, C_SURFACE1.r, C_SURFACE1.g, C_SURFACE1.b, 255);
        SDL_RenderDrawLine(G_ren, 0, 51, 1200, 51);

        for (int t = 0; t < 4; t++) {
            bool active = (current_tab == tab_ids[t]);
            SDL_Color bg = active ? C_SURFACE0 : C_CRUST;
            SDL_Color fg = active ? C_LAVENDER  : C_SUBTEXT;
            draw_btn(tab_btns[t], tab_labels[t], bg, fg, active,
                     point_in_rect(mx_now, my_now, tab_btns[t]));
            if (active) {
                SDL_Rect ul = {tab_btns[t].x, 50, tab_btns[t].w, 2};
                fill_rect(ul, C_LAVENDER);
            }
        }

        //draw_text(700, 14, C_OVERLAY0, f_sm, "CPU Pipeline Simulator  ·  Package 3  ·  Harvard Architecture");

        fill_rect(ctrl_panel, C_MANTLE);
        SDL_Rect cp_sep = {0, 106, 1200, 1};
        fill_rect(cp_sep, C_SURFACE0);

        bool done = prog_done;
        draw_btn(btn_start, "> Start", auto_run ? C_GREEN : C_SURFACE0, auto_run ? C_BASE  : C_GREEN, auto_run, point_in_rect(mx_now,my_now,btn_start));
        draw_btn(btn_stop, "|| Stop", !auto_run ? C_SURFACE0 : C_SURFACE0, C_RED, false, point_in_rect(mx_now,my_now,btn_stop));
        draw_btn(btn_step, ">> Step", C_SURFACE0, C_YELLOW, false, point_in_rect(mx_now,my_now,btn_step));
        draw_btn(btn_reset, "<< Reset", C_SURFACE0, C_LAVENDER, false, point_in_rect(mx_now,my_now,btn_reset));

        draw_btn(btn_fast, "Fast", run_speed_ms==50 ? C_PEACH : C_SURFACE0, run_speed_ms==50 ? C_BASE  : C_SUBTEXT, run_speed_ms==50, point_in_rect(mx_now,my_now,btn_fast));
        draw_btn(btn_med, "Med", run_speed_ms==300 ? C_YELLOW : C_SURFACE0, run_speed_ms==300 ? C_BASE   : C_SUBTEXT, run_speed_ms==300, point_in_rect(mx_now,my_now,btn_med));
        draw_btn(btn_slow, "Slow", run_speed_ms==800 ? C_BLUE : C_SURFACE0, run_speed_ms==800 ? C_BASE : C_SUBTEXT, run_speed_ms==800, point_in_rect(mx_now,my_now,btn_slow));

        const char* status_txt = done ? "DONE" : (auto_run ? "RUNNING" : "PAUSED");
        SDL_Color   status_col = done ? C_GREEN : (auto_run ? C_GREEN : C_YELLOW);
        { SDL_Rect dot = {785, 72, 14, 14}; fill_rect(dot, status_col); }
        draw_text(804, 70, status_col, f_md, status_txt);

        char cyc_hdr[32]; snprintf(cyc_hdr, sizeof(cyc_hdr), "Cycle: %d", gui_cycle_count);
        draw_text(900, 70, C_LAVENDER, f_md, cyc_hdr);

        char pc_hdr[24]; snprintf(pc_hdr, sizeof(pc_hdr), "PC: %d", rf->PC);
        draw_text(1060, 70, C_BLUE, f_md, pc_hdr);

        switch (current_tab) {
            case TAB_MAIN:     draw_main_tab(gui_cycle_count); break;
            case TAB_REGISTER: draw_registers_tab(reg_scroll); break;
            case TAB_MEMORY:   draw_memory_tab(imem_scroll, dmem_scroll); break;
            case TAB_LOG:      draw_log_tab();                 break;
        }

        SDL_RenderPresent(G_ren);
        SDL_Delay(14);
    }

    TTF_CloseFont(f_sm); TTF_CloseFont(f_md); TTF_CloseFont(f_lg);
    SDL_DestroyRenderer(G_ren); SDL_DestroyWindow(win);
    TTF_Quit(); SDL_Quit();
    return 0;
}