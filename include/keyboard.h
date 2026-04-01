#ifndef KEYBOARD_H
#define KEYBOARD_H
#include "common.h"

/* Ozel tuslarin OS tarafindan algilanmasi icin kodlar */
#define KEY_UP    128
#define KEY_DOWN  129
#define KEY_LEFT  130
#define KEY_RIGHT 131
#define KEY_ESC   132
#define KEY_F1    133
#define KEY_F2    134
#define KEY_TAB   '\t'

/* FURKAN OS - Klavye Donanim Surucusu */
void keyboard_init(void);
char keyboard_getchar(void);

#endif
