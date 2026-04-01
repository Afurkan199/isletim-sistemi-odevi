#include "gfx.h"
#include "desktop.h"
#include "terminal.h"
#include "keyboard.h"
#include "common.h"
//#include <stdint.h>

#define MULTIBOOT_MAGIC 0x2BADB002

typedef struct {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t dummy[4];
    uint32_t mmap_length;
    uint32_t mmap_addr;
    uint32_t drives_length;
    uint32_t drives_addr;
    uint32_t config_table;
    uint32_t boot_loader_name;
    uint32_t apm_table;
    uint32_t vbe_control_info;
    uint32_t vbe_mode_info;
    uint16_t vbe_mode;
    uint16_t vbe_interface_seg;
    uint16_t vbe_interface_off;
    uint16_t vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch;
    uint32_t framebuffer_width;
    uint32_t framebuffer_height;
    uint8_t  framebuffer_bpp;
    uint8_t  framebuffer_type;
} __attribute__((packed)) multiboot_info_t;

/* Hata durumunda ekrana basilacak yazi FURKAN OS olarak guncellendi */
static void vga_print_error(const char *msg) {
    volatile uint16_t *vga = (volatile uint16_t *)0xB8000;
    uint8_t attr = 0x4F; /* Kirmizi arka plan, beyaz yazi */
    int i = 0;
    while (msg[i] && i < 80) {
        vga[i] = (uint16_t)((attr << 8) | (uint8_t)msg[i]);
        i++;
    }
}

void kernel_main(uint32_t magic, multiboot_info_t *mbi) {
    uint32_t *fb = 0;
    uint32_t pitch=0, width=0, height=0;

    if (magic == MULTIBOOT_MAGIC && mbi && (mbi->flags & (1<<12))) {
        fb     = (uint32_t *)(uint32_t)mbi->framebuffer_addr;
        pitch  = mbi->framebuffer_pitch;
        width  = mbi->framebuffer_width;
        height = mbi->framebuffer_height;
    }

    if (!fb || width == 0) {
        vga_print_error("FURKAN OS: Grafik modu kurulamadi! [HATA]");
        for(;;) __asm__ volatile("hlt");
    }

    /* Grafik motorunu baslat */
    gfx_init(fb, width, height, pitch);

    /* --- FURKAN OS HAVALI ACILIS (BOOT) EKRANI --- */
    gfx_fill_rect(0, 0, width, height, 0x00000000); /* Tam siyah ekran */
    
    int cx = (width / 2) - 120;
    int cy = (height / 2) - 40;

    gfx_draw_string(cx, cy, "FURKAN OS Baslatiliyor...", 0x0055FF55, 0x00000000);
    
    /* Gecikme dongusu 1 */
    for(volatile int wait=0; wait<40000000; wait++) {}
    
    gfx_draw_string(cx, cy + 20, "[OK] Cekirdek (Kernel) Bellenige Yuklendi.", 0x00FFFFFF, 0x00000000);
    
    /* Gecikme dongusu 2 */
    for(volatile int wait=0; wait<30000000; wait++) {}
    
    gfx_draw_string(cx, cy + 35, "[OK] Grafik Suruculeri Baslatildi.", 0x00FFFFFF, 0x00000000);
    
    /* Gecikme dongusu 3 */
    for(volatile int wait=0; wait<30000000; wait++) {}

    gfx_draw_string(cx, cy + 60, "Masaustu arayuzu hazirlaniyor. Lutfen bekleyin...", 0x00AAAAAA, 0x00000000);
    
    /* Son gecikme */
    for(volatile int wait=0; wait<60000000; wait++) {}
    /* --------------------------------------------- */

    /* Normal isletim sistemi kurulumuna devam et */
    keyboard_init();
    desktop_init();

    int tw=640, th=420;
    int tx=(width-tw)/2;
    int ty=(height-th)/2-15;
    terminal_init(tx, ty, tw, th);

    /* Ýlk çizim */
    desktop_draw();

    /* Ana döngü */
    while (1) {
        char c = keyboard_getchar();
        if (c) {
            desktop_handle_key(c);
            desktop_draw();
        }
    }
}
