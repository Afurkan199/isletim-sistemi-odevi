#include "keyboard.h"
#include "common.h"
//#include <stdint.h>

static int shift_down = 0;
static int extended   = 0;

static uint8_t inb(uint16_t port) {
    uint8_t v;
    __asm__ volatile("inb %1,%0":"=a"(v):"dN"(port));
    return v;
}

/* --- FURKAN OS: Acil Durum (Rage Quit) Yeniden Baslatma --- */
static void emergency_reboot(void) {
    uint8_t d;
    __asm__ volatile("inb $0x64,%0":"=a"(d));
    __asm__ volatile("outb %0,$0x64"::"a"((uint8_t)0xFE));
    __asm__ volatile("hlt");
}

/* Klavye tamponunu bosalt */
static void kb_flush(void) {
    int i = 0;
    while ((inb(0x64) & 1) && i++ < 1000)
        inb(0x60);
}

void keyboard_init(void) {
    shift_down = 0;
    extended   = 0;
    kb_flush();
}

char keyboard_getchar(void) {
    /* Veri hazir mi? */
    if (!(inb(0x64) & 1)) return 0;
    uint8_t sc = inb(0x60);

    /* Extended prefix E0 */
    if (sc == 0xE0) { extended = 1; return 0; }
    if (sc == 0xE1) { extended = 1; return 0; }  /* pause key prefix */

    if (extended) {
        extended = 0;
        if (sc & 0x80) return 0;  /* key up, ignore */
        switch (sc) {
            case 0x48: return KEY_UP;
            case 0x50: return KEY_DOWN;
            case 0x4B: return KEY_LEFT;
            case 0x4D: return KEY_RIGHT;
            case 0x47: return KEY_UP;    /* home -> up fallback */
            case 0x4F: return KEY_DOWN;  /* end  -> down fallback */
        }
        return 0;
    }

    /* Key release - ignore */
    if (sc & 0x80) return 0;

    /* Shift */
    if (sc == 0x2A || sc == 0x36) { shift_down = 1; return 0; }

    /* Special keys */
    switch (sc) {
        case 0x01: return KEY_ESC;
        case 0x0F: return KEY_TAB;
        case 0x3B: return KEY_F1;
        case 0x3C: return KEY_F2;
        case 0x58: emergency_reboot(); return 0; /* F12 Tusu: Aninda Donanimsal Reset! */
        /* Bazi BIOS/QEMU'larda ok tuslari E0 prefix olmadan da gelebilir */
        case 0x48: return KEY_UP;
        case 0x50: return KEY_DOWN;
        case 0x4B: return KEY_LEFT;
        case 0x4D: return KEY_RIGHT;
    }

    /* Shift release */
    if (sc == 0xAA || sc == 0xB6) { shift_down = 0; return 0; }

    static const char sc_map[] = {
        0,0,'1','2','3','4','5','6','7','8','9','0','-','=','\b',
        '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
        0,'a','s','d','f','g','h','j','k','l',';','\'','`',
        0,'\\','z','x','c','v','b','n','m',',','.','/',0,
        '*',0,' '
    };
    static const char sc_shift[] = {
        0,0,'!','@','#','$','%','^','&','*','(',')','_','+','\b',
        '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
        0,'A','S','D','F','G','H','J','K','L',':','"','~',
        0,'|','Z','X','C','V','B','N','M','<','>','?',0,
        '*',0,' '
    };

    if (sc >= sizeof(sc_map)) return 0;
    return shift_down ? sc_shift[sc] : sc_map[sc];
}
