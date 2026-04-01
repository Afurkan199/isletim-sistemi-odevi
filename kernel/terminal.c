#include "terminal.h"
#include "gfx.h"
#include "keyboard.h"
#include "common.h"

//#include <stddef.h>

static int t_x, t_y, t_w, t_h;
static int t_open = 0;

#define MAX_LINES 200
#define LINE_LEN  80
static char lines[MAX_LINES][LINE_LEN];
static int  line_colors[MAX_LINES];
static int  line_count = 0;
static int  scroll_off = 0;

static char input_buf[TERM_BUF];
static int  input_pos = 0;

#define MAX_FILES 16
typedef struct { char name[24]; char content[256]; int is_dir; int used; } FSEntry;
static FSEntry fs[MAX_FILES];
static char cwd[32] = "/";

static int str_eq(const char *a, const char *b) { while(*a&&*b) if(*a++!=*b++) return 0; return *a==*b; }
static int str_starts(const char *s, const char *p) { while(*p) if(*s++!=*p++) return 0; return 1; }
static size_t str_len(const char *s) { size_t n=0; while(*s++) n++; return n; }
static void str_copy(char *d, const char *s) { while((*d++=*s++)); }

static void int_to_str(int n, char *buf) {
    if(!n){buf[0]='0';buf[1]=0;return;}
    int neg=0; char t[12]; int i=0;
    if(n<0){neg=1;n=-n;}
    while(n>0){t[i++]='0'+(n%10);n/=10;}
    if(neg)t[i++]='-';
    int j=0; while(i>0)buf[j++]=t[--i]; buf[j]=0;
}

static void term_add_line(const char *s, int color) {
    if(line_count>=MAX_LINES) {
        for(int i=1;i<MAX_LINES;i++){str_copy(lines[i-1],lines[i]);line_colors[i-1]=line_colors[i];}
        line_count=MAX_LINES-1;
    }
    int i=0; while(*s&&i<LINE_LEN-1) lines[line_count][i++]=*s++;
    lines[line_count][i]=0;
    line_colors[line_count]=color;
    line_count++;
}

static void print(const char *s, int color) { term_add_line(s, color); }
static void print2(const char *a, const char *b, int color) {
    char buf[LINE_LEN]; int i=0;
    while(*a&&i<LINE_LEN-1)buf[i++]=*a++;
    while(*b&&i<LINE_LEN-1)buf[i++]=*b++;
    buf[i]=0; term_add_line(buf,color);
}

static void fs_init(void) {
    for(int i=0;i<MAX_FILES;i++) fs[i].used=0;
    str_copy(fs[0].name,"home");      fs[0].is_dir=1; fs[0].used=1;
    str_copy(fs[1].name,"docs");      fs[1].is_dir=1; fs[1].used=1;
    str_copy(fs[2].name,"readme.txt");str_copy(fs[2].content,"FURKAN OS v1.0 - Hos geldiniz!");fs[2].used=1;
    str_copy(fs[3].name,"notlar.txt");str_copy(fs[3].content,"Isletim sistemi odevi notlari.");fs[3].used=1;
}

static void cmd_help(void) {
    print("", 0);
    print(" +-----------------------------------------+", 2);
    print(" |        FURKAN OS Komut Listesi          |", 2);
    print(" +-----------------------------------------+", 2);
    print(" help           Komut listesi", 1);
    print(" about          Sistem hakkinda", 1);
    print(" sysinfo        Sistem bilgisi", 1);
    print(" kimlik         Kisisel bilgileri goster", 4);
    print(" clear          Ekrani temizle", 1);
    print(" ls             Dosyalari listele", 1);
    print(" mkdir <ad>     Klasor olustur", 1);
    print(" rm <ad>        Dosya/klasor sil", 1);
    print(" cat <dosya>    Dosya icerigini goster", 1);
    print(" calc <ifade>   Hesap makinesi (5 + 3)", 1);
    print(" echo <metin>   Yazi yaz", 1);
    print(" reboot         Yeniden baslat", 1);
    print(" ESC            Terminali kapat", 1);
    print(" +-----------------------------------------+", 2);
    print("", 0);
}

static void cmd_kimlik(void) {
    print("", 0);
    print(" +-- Gelistirici Bilgileri ----------------+", 2);
    print(" Isim   : Ahmet Furkan Ozdemir", 1);
    print(" Okul   : Kastamonu Universitesi", 1);
    print(" Bolum  : Bilgisayar Muhendisligi", 1);
    print(" +-----------------------------------------+", 2);
    print("", 0);
}

static void cmd_about(void) {
    print("", 0);
    print("  FFFFF UU  UU RRRRR  KK  KK  AAAAA NN  NN", 2);
    print("  FF    UU  UU RR  RR KK KK  AA   AA NNN NN", 2);
    print("  FFFF  UU  UU RRRRR  KKKK   AAAAAAA NN NNN", 2);
    print("  FF    UU  UU RR  RR KK KK  AA   AA NN  NN", 2);
    print("  FF     UUUU  RR  RR KK  KK AA   AA NN  NN", 2);
    print("", 0);
    print(" x86 32-bit GUI Isletim Sistemi (v1.0)", 1);
    print(" VESA 800x600x32 Grafik Modu", 1);
    print(" C + NASM ile gelistirilmistir.", 1);
    print("", 0);
}

static void cmd_sysinfo(void) {
    print("", 0);
    print(" +-- Sistem Bilgisi ----------------------+", 2);
    print(" OS      : FURKAN OS v1.0", 1);
    print(" Mimari  : x86 32-bit Protected Mode", 1);
    print(" Grafik  : VESA 800x600x32bpp", 1);
    print(" Bellek  : 64MB", 1);
    print(" Kernel  : Monolitik C+NASM", 1);
    print(" +----------------------------------------+", 2);
    print("", 0);
}

static void cmd_ls(void) {
    print("", 0);
    print2(" Konum: ", cwd, 2);
    print(" +-- Dosyalar ---+", 2);
    int found=0;
    for(int i=0;i<MAX_FILES;i++){
        if(!fs[i].used) continue;
        char buf[LINE_LEN]; int j=0;
        buf[j++]=' '; buf[j++]=' ';
        const char *pre = fs[i].is_dir ? "[K] " : "[D] ";
        while(*pre) buf[j++]=*pre++;
        const char *n=fs[i].name; while(*n&&j<LINE_LEN-1)buf[j++]=*n++;
        buf[j]=0;
        print(buf, fs[i].is_dir ? 2 : 1);
        found++;
    }
    if(!found) print("  (bos)", 0);
    print(" +----------------+", 2);
    print("", 0);
}

static void cmd_mkdir(const char *name) {
    if(!str_len(name)){print(" Kullanim: mkdir <ad>",3);return;}
    for(int i=0;i<MAX_FILES;i++) if(fs[i].used&&str_eq(fs[i].name,name)){print(" [!] Zaten var!",3);return;}
    for(int i=0;i<MAX_FILES;i++) if(!fs[i].used){str_copy(fs[i].name,name);fs[i].is_dir=1;fs[i].used=1;print2(" [OK] Olusturuldu: ",name,1);return;}
    print(" [!] Dosya sistemi dolu!",3);
}

static void cmd_rm(const char *name) {
    for(int i=0;i<MAX_FILES;i++) if(fs[i].used&&str_eq(fs[i].name,name)){fs[i].used=0;print2(" [OK] Silindi: ",name,1);return;}
    print2(" [!] Bulunamadi: ",name,3);
}

static void cmd_cat(const char *name) {
    for(int i=0;i<MAX_FILES;i++) if(fs[i].used&&!fs[i].is_dir&&str_eq(fs[i].name,name)){
        print2(" --- ",name,2); print2("  ",fs[i].content,0); print("",0); return;
    }
    print2(" [!] Bulunamadi: ",name,3);
}

static void cmd_calc(const char *expr) {
    int a=0,b=0; char op=0; const char *p=expr;
    int neg=0; if(*p=='-'){neg=1;p++;}
    while(*p>='0'&&*p<='9'){a=a*10+(*p-'0');p++;} if(neg)a=-a;
    while(*p==' ')p++;
    if(*p=='+'||*p=='-'||*p=='*'||*p=='/'){op=*p++;} else{print(" Ornek: calc 5 + 3",3);return;}
    while(*p==' ')p++;
    neg=0; if(*p=='-'){neg=1;p++;}
    while(*p>='0'&&*p<='9'){b=b*10+(*p-'0');p++;} if(neg)b=-b;
    int result=0,err=0;
    if(op=='+')result=a+b; else if(op=='-')result=a-b;
    else if(op=='*')result=a*b; else if(op=='/'){if(!b)err=1;else result=a/b;}
    char ra[12],rb[12],rr[12];
    int_to_str(a,ra);int_to_str(b,rb);int_to_str(result,rr);
    char buf[64]; int i=0;
    buf[i++]=' '; const char *s=ra; while(*s)buf[i++]=*s++;
    buf[i++]=' ';buf[i++]=op;buf[i++]=' ';
    s=rb; while(*s)buf[i++]=*s++;
    buf[i++]=' ';buf[i++]='=';buf[i++]=' ';
    s=err?"HATA!":rr; while(*s)buf[i++]=*s++;
    buf[i]=0; print(buf, err?3:4);
    print("",0);
}

static void cmd_echo(const char *args) {
    char buf[LINE_LEN]; buf[0]=' '; buf[1]=' '; int i=2;
    while(*args&&i<LINE_LEN-1)buf[i++]=*args++;
    buf[i]=0; print(buf,0);
}

static void cmd_reboot(void) {
    print(" Yeniden baslatiliyor...",3);
    uint8_t d; __asm__ volatile("inb $0x64,%0":"=a"(d));
    __asm__ volatile("outb %0,$0x64"::"a"((uint8_t)0xFE));
    __asm__ volatile("hlt");
}

static void add_prompt(void) {
    char buf[64]; int i=0;
    const char *pre="+--[FURKAN_OS]--[";
    while(*pre)buf[i++]=*pre++;
    const char *c=cwd; while(*c)buf[i++]=*c++;
    buf[i++]=']'; buf[i]=0;
    print(buf,1);
}

static void parse_command(char *line) {
    if(!str_len(line)) return;
    if(str_starts(line,"echo "))  {cmd_echo(line+5);   return;}
    if(str_starts(line,"mkdir ")) {cmd_mkdir(line+6);  return;}
    if(str_starts(line,"rm "))    {cmd_rm(line+3);     return;}
    if(str_starts(line,"cat "))   {cmd_cat(line+4);    return;}
    if(str_starts(line,"calc "))  {cmd_calc(line+5);   return;}
    if(str_eq(line,"help"))       {cmd_help();         return;}
    if(str_eq(line,"clear"))      {line_count=0;scroll_off=0;return;}
    if(str_eq(line,"about"))      {cmd_about();        return;}
    if(str_eq(line,"sysinfo"))    {cmd_sysinfo();      return;}
    if(str_eq(line,"ls"))         {cmd_ls();           return;}
    if(str_eq(line,"kimlik"))     {cmd_kimlik();       return;}
    if(str_eq(line,"reboot"))     {cmd_reboot();       return;}
    
    char buf[80]; buf[0]=' '; buf[1]=' '; int i=2;
    const char *s="[!] Bilinmeyen komut: "; while(*s)buf[i++]=*s++;
    s=line; while(*s&&i<78)buf[i++]=*s++;
    buf[i]=0; print(buf,3);
}

void terminal_init(int x, int y, int w, int h) {
    t_x=x; t_y=y; t_w=w; t_h=h;
    t_open=0;
    line_count=0; scroll_off=0;
    input_pos=0; input_buf[0]=0;
    fs_init();
    print(" FURKAN OS v1.0 - Terminal", 2);
    print(" 'help' yazin  |  ESC = kapat", 1);
    print(" ----------------------------------------", 2);
    print("", 0);
    add_prompt();
}

int terminal_is_open(void) { return t_open; }

void terminal_toggle(void) {
    t_open=!t_open;
}

void terminal_handle_key(char c) {
    if(!t_open) return;
    if(c==KEY_ESC || c==KEY_F2) { t_open=0; return; }

    if(c==KEY_UP)   { if(scroll_off>0)scroll_off--; return; }
    if(c==KEY_DOWN) { scroll_off++; return; }

    if(c=='\n') {
        input_buf[input_pos]=0;
        if(line_count>0) {
            char *last=lines[line_count-1];
            int j=0; while(last[j])j++;
            const char *s=input_buf;
            while(*s&&j<LINE_LEN-1)last[j++]=*s++;
            last[j]=0;
        }
        parse_command(input_buf);
        input_pos=0; input_buf[0]=0;
        add_prompt();
        int visible=(t_h-50)/11;
        if(line_count>visible) scroll_off=line_count-visible;
        return;
    }
    if(c=='\b'){
        if(input_pos>0){input_pos--;input_buf[input_pos]=0;}
        return;
    }
    if(c>=32&&c<127&&input_pos<TERM_BUF-1){
        input_buf[input_pos++]=c;
        input_buf[input_pos]=0;
    }
}

void terminal_draw(void) {
    if(!t_open) return;

    /* Pencere gölgesi (Soft Tema) */
    gfx_fill_rect(t_x+4, t_y+4, t_w, t_h, 0x00E2E8F0);

    /* Pencere arka planý (Beyaz/Soft Gri) */
    gfx_fill_rect(t_x, t_y, t_w, t_h, 0x00F8FAFC);
    gfx_draw_rect(t_x, t_y, t_w, t_h, 0x0093C5FD);
    gfx_draw_rect(t_x+1, t_y+1, t_w-2, t_h-2, 0x00E2E8F0);

    /* Baþlýk çubuðu (Soft Mavi) */
    gfx_fill_rect(t_x+1, t_y+1, t_w-2, 24, 0x00E0E7FF);
    gfx_fill_rect(t_x+1, t_y+1, t_w-2, 1, 0x0093C5FD);

    /* Baþlýk yazýsý (Koyu Indigo) */
    gfx_draw_string(t_x+10, t_y+8, "Furkan OS Konsol  [ESC=Kapat]", 0x003730A3, 0x00E0E7FF);

    /* Kapat X butonu (Soft Kýrmýzý) */
    gfx_fill_rect(t_x+t_w-26, t_y+3, 22, 20, 0x00FECACA);
    gfx_draw_rect(t_x+t_w-26, t_y+3, 22, 20, 0x00F87171);
    gfx_draw_string(t_x+t_w-20, t_y+8, "X", 0x00991B1B, 0x00FECACA);

    /* Ýçerik alaný */
    int cx=t_x+8;
    int cy=t_y+28;
    int content_h=t_h-50;
    int visible=content_h/11;

    int start=scroll_off;
    if(start<0) start=0;
    if(line_count>visible && start>line_count-visible) start=line_count-visible;
    if(start<0) start=0;

    for(int i=0;i<visible&&(start+i)<line_count;i++){
        uint32_t color;
        switch(line_colors[start+i]){
            case 1: color=0x00059669; break; /* Yeþil */
            case 2: color=0x002563EB; break; /* Mavi */
            case 3: color=0x00DC2626; break; /* Kýrmýzý */
            case 4: color=0x00D97706; break; /* Turuncu/Sarý */
            default: color=0x00475569; break; /* Koyu Gri */
        }
        gfx_draw_string(cx, cy+i*11, lines[start+i], color, 0x00F8FAFC);
    }

    /* Input alaný (Tam Beyaz) */
    int iy=t_y+t_h-20;
    gfx_fill_rect(t_x+1, iy-2, t_w-2, 18, 0x00FFFFFF);
    gfx_draw_hline(t_x+1, iy-2, t_w-2, 0x00CBD5E1);

    /* $ prompt + input */
    char disp[LINE_LEN+4];
    int di=0;
    disp[di++]='$'; disp[di++]=' ';
    const char *ib=input_buf;
    while(*ib&&di<LINE_LEN+1)disp[di++]=*ib++;
    disp[di++]='_';
    disp[di]=0;
    gfx_draw_string(cx, iy+3, disp, 0x00059669, 0x00FFFFFF);
}
