#ifndef TERMINAL_H
#define TERMINAL_H
#include "common.h"

/* Maksimum komut satiri uzunlugu */
#define TERM_BUF 128

/* FURKAN OS - Konsol Sistemi */
void terminal_init(int x, int y, int w, int h);
int  terminal_is_open(void);
void terminal_toggle(void);
void terminal_handle_key(char c);
void terminal_draw(void);

#endif
