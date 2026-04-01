#include "desktop.h"
#include "gfx.h"
#include "terminal.h"
#include "keyboard.h"
#include "common.h"
//#include <stdint.h>

#define TASKBAR_H   32
#define ICON_W      72
#define ICON_H      80

typedef struct {
    int x, y;
    const char *label;
    const char *icon_char;
    int selected;
} Icon;

/* Ýkon isimleri */
static Icon icons[] = {
    { 30,  50, "Konsol",  ">", 0 },
    { 30, 160, "Bilgi",   "i", 0 },
    { 30, 270, "Ayarlar", "O", 0 },
};
#define ICON_COUNT 3
static int focused_icon = 0;

static int cur_x = 400;
static int cur_y = 300;
#define CUR_SPEED 12

static int fake_sec=0, fake_min=15, fake_hour=14;
static int tick_cnt=0;
static int wallpaper_drawn=0;

static void tick_clock(void) {
    tick_cnt++;
    if(tick_cnt < 800) return;
    tick_cnt=0;
    if(++fake_sec>=60){fake_sec=0; if(++fake_min>=60){fake_min=0; if(++fake_hour>=24)fake_hour=0;}}
}

static void int2str2(int n, char *buf) {
    buf[0]='0'+(n/10); buf[1]='0'+(n%10); buf[2]=0;
}

/* ¦¦ Duvar kaðýdý (Soft Tema) ¦¦ */
static void draw_wallpaper(void) {
    if(wallpaper_drawn) return;

    /* Soft Pastel Mavi arka plan */
    gfx_fill_rect(0, 0, SCREEN_W, SCREEN_H-TASKBAR_H, 0x00F0F4F8);

    /* Daha açýk, göz yormayan ýzgara deseni */
    for(int y=0; y<SCREEN_H-TASKBAR_H; y+=40)
        gfx_draw_hline(0, y, SCREEN_W, 0x00E1E8F0);
    for(int x=0; x<SCREEN_W; x+=40)
        gfx_draw_vline(x, 0, SCREEN_H-TASKBAR_H, 0x00E1E8F0);

    /* Üst baþlýk þeridi (Pastel Lacivert/Mor) */
    gfx_fill_rect(0, 0, SCREEN_W, 3, 0x00C7D2FE);

    /* Merkez logo - Yumuþak Koyu Gri metin */
    gfx_draw_string(280, 12, "FURKAN OS v1.0 - x86 32bit", 0x0094A3B8, 0x00F0F4F8);
    gfx_draw_string(279, 11, "FURKAN OS v1.0 - x86 32bit", 0x00334155, 0x00F0F4F8);

    /* Sol panel arka planý (Temiz Beyaz) */
    gfx_fill_rect(0, 0, 120, SCREEN_H-TASKBAR_H, 0x00FFFFFF);
    gfx_draw_vline(120, 0, SCREEN_H-TASKBAR_H, 0x00E2E8F0);

    wallpaper_drawn=1;
}

/* ¦¦ Ýkon çiz ¦¦ */
static void draw_icon(int idx) {
    Icon *ic = &icons[idx];
    /* Seçiliyse soft mavi, deðilse açýk gri/beyaz tonlar */
    uint32_t bg  = ic->selected ? 0x00DBEAFE : 0x00F8FAFC;
    uint32_t bdr = ic->selected ? 0x0093C5FD : 0x00E2E8F0;
    uint32_t fg  = ic->selected ? 0x001E3A8A : 0x0064748B;

    gfx_fill_rect(ic->x, ic->y, ICON_W, ICON_H, bg);
    gfx_draw_rect(ic->x, ic->y, ICON_W, ICON_H, bdr);

    if(ic->selected) {
        gfx_draw_rect(ic->x+1, ic->y+1, ICON_W-2, ICON_H-2, 0x00BFDBFE);
    }

    /* Ýkon sembolü */
    int sx = ic->x + ICON_W/2 - 4;
    int sy = ic->y + 18;
    for(int dy=0; dy<3; dy++)
        for(int dx=0; dx<3; dx++)
            gfx_draw_char(sx+dx, sy+dy, ic->icon_char[0], fg, bg);
    gfx_draw_char(sx+3, sy+3, ic->icon_char[0], ic->selected ? 0x003B82F6 : 0x0094A3B8, bg);

    /* Etiket */
    int llen = 0;
    while(ic->label[llen]) llen++;
    int lx = ic->x + (ICON_W - llen*9)/2;
    if(lx < ic->x) lx = ic->x+2;
    gfx_draw_string(lx, ic->y+ICON_H-14, ic->label, fg, bg);
}

/* ¦¦ Görev çubuðu ¦¦ */
static void draw_taskbar(void) {
    /* Görev çubuðu arka planý (Beyaz) ve üst çizgisi */
    gfx_fill_rect(0, SCREEN_H-TASKBAR_H, SCREEN_W, TASKBAR_H, 0x00FFFFFF);
    gfx_fill_rect(0, SCREEN_H-TASKBAR_H, SCREEN_W, 1, 0x00E2E8F0);

    /* BAÞLAT butonu (Soft Mavi/Mor) */
    gfx_fill_rect(4, SCREEN_H-TASKBAR_H+4, 80, 24, 0x00E0E7FF);
    gfx_draw_rect(4, SCREEN_H-TASKBAR_H+4, 80, 24, 0x00A5B4FC);
    gfx_draw_string(14, SCREEN_H-TASKBAR_H+11, "BASLAT", 0x003730A3, 0x00E0E7FF);

    /* Konsol görev düðmesi */
    uint32_t tbg = terminal_is_open() ? 0x00DBEAFE : 0x00F1F5F9;
    uint32_t tbr = terminal_is_open() ? 0x0093C5FD : 0x00E2E8F0;
    gfx_fill_rect(92, SCREEN_H-TASKBAR_H+4, 88, 24, tbg);
    gfx_draw_rect(92, SCREEN_H-TASKBAR_H+4, 88, 24, tbr);
    gfx_draw_string(105, SCREEN_H-TASKBAR_H+11, "Konsol", 0x00334155, tbg);

    /* Ipuçlarý */
    if(terminal_is_open()) {
        gfx_draw_string(200, SCREEN_H-TASKBAR_H+11, "ESC=Kapat  Tab=Kaydir", 0x0094A3B8, 0x00FFFFFF);
    } else {
        gfx_draw_string(200, SCREEN_H-TASKBAR_H+11, "F1=Konsol  Tab=Ikon Sec  Enter=Ac", 0x0094A3B8, 0x00FFFFFF);
    }

    /* Saat bölümü */
    char h[3],m[3],s[3],ts[9];
    int2str2(fake_hour,h); int2str2(fake_min,m); int2str2(fake_sec,s);
    ts[0]=h[0];ts[1]=h[1];ts[2]=':';ts[3]=m[0];ts[4]=m[1];ts[5]=':';ts[6]=s[0];ts[7]=s[1];ts[8]=0;
    gfx_fill_rect(SCREEN_W-80, SCREEN_H-TASKBAR_H+4, 76, 24, 0x00F8FAFC);
    gfx_draw_rect(SCREEN_W-80, SCREEN_H-TASKBAR_H+4, 76, 24, 0x00E2E8F0);
    gfx_draw_string(SCREEN_W-74, SCREEN_H-TASKBAR_H+11, ts, 0x00475569, 0x00F8FAFC);
}

/* ¦¦ Ýmleç (Soft Gri/Mavi) ¦¦ */
static int prev_cx=-1, prev_cy=-1;
static void draw_cursor(void) {
    if(prev_cx>=0) {
        /* Ýmleci silerken doðru arka plan rengini veriyoruz (sol menüdeyse beyaz, saðdaysa mavi) */
        uint32_t clear_color = (prev_cx < 120) ? 0x00FFFFFF : 0x00F0F4F8;
        gfx_fill_rect(prev_cx, prev_cy, 14, 16, clear_color);
        if((prev_cx%40)<2 || (prev_cy%40)<2)
            gfx_fill_rect(prev_cx, prev_cy, 14, 16, clear_color);
    }
    prev_cx=cur_x; prev_cy=cur_y;

    /* Ýmleç rengi yumuþak arduvaz grisi */
    uint32_t cc=0x0064748B;
    for(int i=0;i<12;i++) gfx_put_pixel(cur_x, cur_y+i, cc);
    for(int i=0;i<10;i++) gfx_put_pixel(cur_x+i, cur_y, cc);
    for(int i=1;i<8;i++) gfx_put_pixel(cur_x+i, cur_y+i, cc);
    /* Gölge */
    for(int i=0;i<12;i++) gfx_put_pixel(cur_x+1, cur_y+i+1, 0x0094A3B8);
}

/* ¦¦ Public API ¦¦ */
void desktop_init(void) {
    for(int i=0;i<ICON_COUNT;i++) icons[i].selected=(i==0);
    focused_icon=0;
    cur_x=400; cur_y=300;
    wallpaper_drawn=0;
}

void desktop_draw(void) {
    tick_clock();
    draw_wallpaper();
    for(int i=0;i<ICON_COUNT;i++) draw_icon(i);
    draw_taskbar();
    if(terminal_is_open()) terminal_draw();
    if(!terminal_is_open()) draw_cursor();
}

void desktop_handle_key(char c) {
    if(terminal_is_open()) {
        terminal_handle_key(c);
        return;
    }

    if(c==KEY_UP)    { cur_y-=CUR_SPEED; if(cur_y<0)cur_y=0; }
    if(c==KEY_DOWN)  { cur_y+=CUR_SPEED; if(cur_y>SCREEN_H-TASKBAR_H-10)cur_y=SCREEN_H-TASKBAR_H-10; }
    if(c==KEY_LEFT)  { cur_x-=CUR_SPEED; if(cur_x<0)cur_x=0; }
    if(c==KEY_RIGHT) { cur_x+=CUR_SPEED; if(cur_x>SCREEN_W-10)cur_x=SCREEN_W-10; }

    if(c==KEY_TAB || c=='\t') {
        icons[focused_icon].selected=0;
        focused_icon=(focused_icon+1)%ICON_COUNT;
        icons[focused_icon].selected=1;
        cur_x=icons[focused_icon].x+ICON_W/2;
        cur_y=icons[focused_icon].y+ICON_H/2;
        wallpaper_drawn=0; 
    }

    if(c=='\n' || c==' ') {
        if(focused_icon==0) terminal_toggle();
    }

    if(c==KEY_F1) {
        if(!terminal_is_open()) terminal_toggle();
        return;
    }
}
