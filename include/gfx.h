#ifndef GFX_H
#define GFX_H
#include "common.h"
//#include <stdint.h>

/* Ekran Cozunurlugu */
#define SCREEN_W 800
#define SCREEN_H 600

/* FURKAN OS - Temel Grafik Motoru Fonksiyonlari */
void gfx_init(uint32_t *fb, uint32_t w, uint32_t h, uint32_t pitch);
void gfx_put_pixel(int x, int y, uint32_t color);

/* Geometri Cizimleri */
void gfx_fill_rect(int x, int y, int w, int h, uint32_t color);
void gfx_draw_rect(int x, int y, int w, int h, uint32_t color);
void gfx_draw_hline(int x, int y, int len, uint32_t color);
void gfx_draw_vline(int x, int y, int len, uint32_t color);

/* --- Yeni Eklenen Donanimsal Cizim Algoritmalari --- */
void gfx_draw_line(int x0, int y0, int x1, int y1, uint32_t color);
void gfx_fill_circle(int cx, int cy, int r, uint32_t color);
void gfx_draw_circle(int cx, int cy, int r, uint32_t color);

/* Metin ve Karakter Cizimleri */
void gfx_draw_char(int x, int y, unsigned char c, uint32_t fg, uint32_t bg);
void gfx_draw_string(int x, int y, const char *s, uint32_t fg, uint32_t bg);

int gfx_char_width(void);
int gfx_char_height(void);

#endif
