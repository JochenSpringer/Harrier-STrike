/* Harrier Strike ST - ein eigenes horizontal scrollendes Flugspiel fuer den Atari ST
 * (ST-Low 320x200, 16 Farben, TOS 1.04 / EmuTOS). Freistehendes C fuer m68k-gcc. */
#include "gfx.h"
#define COLD __attribute__((optimize("Os")))   /* selten gebraucht: klein statt schnell */
#define HS_VERSION "1.3"
/* Testschalter (-DTEST...) machen eine Testversion; die zeigt "TEST" im Titel und darf nie ins Release */
#if defined(TESTSTART) || defined(TESTINVUL) || defined(TESTKEYS) || defined(TESTLEVEL) || defined(TESTSPEED) || defined(TESTSCORE) || defined(TESTWEATHER) || defined(TESTNIGHT) || defined(TESTFOG) || defined(TESTBOLT) || defined(TESTPERF) || defined(TESTWHALE) || defined(TESTFLAK)
#define HS_TESTBUILD 1
static const char hs_testmark[] = "HS-TESTBUILD";
#endif
#define PERFWIN 31
#ifdef TESTKEYS
#define CHUTE_ODDS 1
#else
#define CHUTE_ODDS 3
#endif


typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
typedef short s16;
typedef long s32;

/* aus sys.s */
extern long gemdos_super(long);
extern short xb_getrez(void);
extern void *xb_physbase(void);
extern void *xb_logbase(void);
extern void xb_setscreen(void *, void *, long);
extern void xb_vsync(void);
extern void *linea_font8(void);
extern void linea_hidemouse(void);
extern void linea_showmouse(void);
extern void hw_install(void);
extern void hw_restore(void);
extern void fast_clear(void *dst, long bytes);
extern void blit_rows(void *dst, void *src, short rows, short stride);
extern void sv_shift(const u16 *w, u16 *a, u16 *pa, short sh, short rows);
extern void sv_copy(const u16 *w, u16 *a, short rows);
extern void c2p_rows(const u8 *colbuf4, u16 *sw, const u32 *tab, short rows);
extern void land_fill(u8 *col, const u8 *lut, const u8 *nz, short d, short rows);
extern void spr_fast(u16 *dst, const u16 *d, short W, short h, short sh, short skip);
extern void spr_mono(u16 *dst, const u16 *d, short W, short h, short sh, short skip);
extern volatile u32 vbl_count;
extern volatile u8 vbl_chain;
extern volatile u8 vbl_ta;
extern short f_open(const char *name, short mode);
extern short f_create(const char *name);
extern long f_read(short h, long len, void *buf);
extern long f_write(short h, long len, void *buf);
extern void f_close(short h);
extern volatile u8 keytab[128];
extern volatile u8 joy0, joy1, last_key;
extern u16 raster_tab[32];

#define HW_PAL ((volatile u16 *)0xffff8240)
#define PSG_SEL (*(volatile u8 *)0xffff8800)
#define PSG_WR (*(volatile u8 *)0xffff8802)

/* ---------------- Konstanten ---------------- */
#define PF_TOP 16          /* erste Zeile des Spielfelds unter der Anzeige */
#define TERR_Y 136         /* erste Zeile des Gelaendestreifens */
#define TERR_H 64
#define RING 24
#define RINGW (RING * 2)
#define SEA_H 8            /* Wasseroberflaeche ueber Unterkante */
#define LEVEL_STRIPS 340
#define LEVEL_PX (LEVEL_STRIPS * 16)

enum { T_SEA, T_BEACH, T_GRASS, T_FOREST, T_ROCK, T_SNOW, T_DECK, T_ISLAND,
       T_PAD, T_BASE, T_BRIDGE, T_CITY };

enum { O_NONE, O_TANK, O_FLAK, O_RADAR, O_FUEL, O_BUNKER, O_SHIP, O_LAUNCHER, O_JEEP, O_HOUSE, O_TOWER, O_PALACE, O_CASTLE, O_SUB, O_CRUISER, O_JET, O_HELI, O_AMINE, O_GMISSILE,
       O_MISSILE, O_SHELL, O_BOMB, O_BULLET, O_EXPLO, O_STAR, O_SMOKE, O_WRECK, O_MAST, O_PARKED, O_DEBRIS, O_CHUTE, O_RUIN, O_DEPOT, O_SPLASH, O_WHALE, O_CGUN, O_FSHOT, O_CIVIL, O_ECAR, O_ALLY };

static const u16 palette[16] = {
    0x257, 0x013, 0x136, 0x764, 0x250, 0x130, 0x420, 0x543,
    0x333, 0x777, 0x000, 0x700, 0x760, 0x555, 0x341, 0x234 };

/* ---------------- Speicher ---------------- */
static u8 scrmem[2 * 32000 + 256];
static u8 *screens[2];
static int backbuf;
static u16 vbuf[8][TERR_H][RINGW * 4];   /* vorgeschobene Gelaendestreifen */
static u8 hmap[LEVEL_PX + 32];
static u8 tmap[LEVEL_PX + 32];
static u8 hcut[LEVEL_PX + 32];   /* Traeger: unten weggeschnittene Rumpfzeilen (Bug/Heck) */
static short pub_x[12], n_pub;   /* Hafenkneipen: Lage -> Leuchtreklame */
static u8 font8[256][8];

static u16 old_pal[16];
static short old_rez;
static void *old_phys, *old_log;

/* ---------------- Zufall ---------------- */
static u16 rnd_state = 12345;
static u16 rnd(void)
{
    u16 x = rnd_state;
    x ^= x << 7; x ^= x >> 9; x ^= x << 8;
    rnd_state = x;
    return x;
}
static short rndr(short n) { return (short)((u16)(rnd() & 0x7fff) % (u16)n); }

/* ---------------- Ton (YM2149) ---------------- */
static volatile u8 snd_engine_vol, snd_engine_noise = 5;
static volatile u16 snd_engine_target = 0x200;
static volatile short sfx_b_t, sfx_b_kind, sfx_c_t, sfx_click;
static volatile u16 sfx_b_per;
static u8 psg_r7;

/* Auswahl und Wert in einem Langwort-Zugriff: der Sample-Interrupt kann nicht dazwischenfunken */
static void psg(u8 r, u8 v) { *(volatile u32 *)0xffff8800 = ((u32)r << 24) | ((u32)v << 8); }
#include "horn.h"
extern void smp_start(const u8 *p, short n, short tddr);
extern void smp_stop(void);
extern volatile u16 smp_cnt;
#include "music.h"
static volatile short music_on, mus_pos, mus_t, mus_vm, mus_vb;

static void music_tick(void)
{
    if (--mus_t <= 0) {
        u16 m = mus_mel[mus_pos], b = mus_bass[mus_pos];
        mus_t = 7;
        if (m > 1) { psg(2, (u8)m); psg(3, (u8)(m >> 8)); mus_vm = 13 * 2; }
        else if (m == 0) mus_vm = 0;
        if (b > 1) { psg(0, (u8)b); psg(1, (u8)(b >> 8)); mus_vb = 12 * 2; }
        else if (b == 0) mus_vb = 0;
        if (++mus_pos >= MUS_LEN) mus_pos = 0;
    }
    if (mus_vm > 14) mus_vm--;
    if (mus_vb > 10) mus_vb--;
    psg(9, (u8)(mus_vm >> 1));
    psg(8, (u8)(mus_vb >> 1));
}

static volatile short thunder_d, thunder_t, blow_t, splash_t;   /* Donner: Verzoegerung, Dauer */
static volatile short horn_on;                 /* Nebelhorn-Sample laeuft (Kanaele A+B) */
static u8 cur_mix = 0xff;
static void set_mix(u8 m) { if (m != cur_mix) { cur_mix = m; psg(7, (u8)((psg_r7 & 0xc0) | m)); } }
static void smp_play(const u8 *p, short n, short tddr)
{
    if (horn_on || music_on) return;
    horn_on = 1;
    set_mix(0x1f);              /* A, B: weder Ton noch Rauschen -> Lautstaerke als DAC; C Rauschen */
    smp_start(p, n, tddr);
}
static void horn_play(void) {
#ifndef NOHORN
    smp_play(horn_smp, HORN_LEN, HORN_TDDR);
#endif
}
void sound_tick(void)
{
    static u8 wob;
    static u16 eng_per = 0x260;
    if (music_on) { music_tick(); return; }
    wob++;
    if (horn_on && smp_cnt == 0) { horn_on = 0; psg(8, 0); psg(9, 0); }
    if (!horn_on) {
        /* Kanal A: Triebwerk = Ton UND Rauschen (rauhes Fauchen), Drehzahl gleitet zum Ziel */
        u16 per;
        set_mix(0x14);          /* Ton A+B, Rauschen A+C */
        if (eng_per + 5 < snd_engine_target) eng_per += 5;
        else if (eng_per > snd_engine_target + 5) eng_per -= 5;
        else eng_per = snd_engine_target;
        per = (u16)(eng_per + ((wob & 3) == 0 ? 6 : (wob & 3) == 2 ? -6 : 0));   /* Turbinenflattern */
        psg(0, (u8)per); psg(1, (u8)(per >> 8));
        psg(8, snd_engine_vol);
        if (!sfx_c_t && !sfx_click && !thunder_t && !blow_t && !splash_t) psg(6, snd_engine_noise);
    }
    /* Kanal B: Effekte */
    if (horn_on) {
        if (sfx_b_t > 0) sfx_b_t--;
    } else if (sfx_b_t > 0) {
        sfx_b_t--;
        switch (sfx_b_kind) {
        case 1: sfx_b_per += 24; psg(9, (u8)(sfx_b_t + 7)); break;       /* Kanone */
        case 2: sfx_b_per += 6; psg(9, 10); break;                      /* Bombe pfeift */
        case 3: sfx_b_per = (u16)((sfx_b_t & 8) ? 0x60 : 0x48); psg(9, 12); break; /* Tanken */
        case 4: sfx_b_per = (u16)(0x200 - (sfx_b_t & 0x30) * 4); psg(9, 11); break; /* Warnung */
        case 5: sfx_b_per = (u16)(0x40 + (sfx_b_t & 12) * 4); psg(9, 13); break; /* Jubel */
        case 6: sfx_b_per -= 12; psg(9, (u8)(8 + (sfx_b_t >> 3))); break;      /* Raketenstart */
        case 7: { static u16 bs = 7;                                        /* Blubbern */
            bs = (u16)(bs * 25173 + 13849);
            if ((sfx_b_t & 1) == 0) sfx_b_per = (u16)(0x200 + (bs >> 7));
            psg(9, (u8)((sfx_b_t & 3) == 3 ? 0 : 12)); break; }
        }
        psg(2, (u8)sfx_b_per);
        psg(3, (u8)(sfx_b_per >> 8));
        if (sfx_b_t == 0) psg(9, 0);
    } else if (snd_engine_vol) {   /* Kanal B frei: leises Turbinenpfeifen ueber dem Fauchen */
        u16 w = (u16)((snd_engine_target >> 3) + 0x18 + ((wob & 8) ? 1 : 0));
        psg(2, (u8)w); psg(3, (u8)(w >> 8));
        psg(9, (u8)(snd_engine_vol > 6 ? snd_engine_vol - 6 : 0));
    }
    /* Kanal C: Rauschen fuer Explosionen */
    if (sfx_click > 0) {   /* kurzes Knacken: hohes Rauschen, 3 Bilder */
        psg(6, 1);
        psg(10, (u8)(sfx_click * 5));
        sfx_click--;
        if (!sfx_click && !sfx_c_t) psg(10, 0);
    } else if (sfx_c_t > 0) {
        sfx_c_t--;
        psg(6, (u8)(31 - (sfx_c_t >> 2)));
        psg(10, (u8)(sfx_c_t > 30 ? 15 : sfx_c_t >> 1));
    } else if (splash_t > 0) {    /* Platschen: helles, kurzes Rauschen */
        splash_t--;
        psg(6, (u8)(4 + (12 - splash_t) / 2));
        psg(10, (u8)(splash_t > 8 ? 14 : splash_t + 5));
        if (!splash_t) psg(10, 0);
    } else if (blow_t > 0) {      /* Blas des Wals: zischendes Pusten */
        blow_t--;
        psg(6, 2);
        psg(10, (u8)(blow_t > 18 ? 13 : (blow_t * 13) / 18));
        if (!blow_t) psg(10, 0);
    } else if (thunder_t > 0) {   /* Donner: tiefes, rollendes Rauschen */
        short v;
        thunder_t--;
        psg(6, (u8)(31 - ((thunder_t >> 2) & 3)));
        v = thunder_t > 56 ? 15 : (thunder_t >> 2);
        if (((thunder_t * 7) & 13) == 5 && v > 3) v -= 3;
        psg(10, (u8)v);
    }
    if (thunder_d > 0 && --thunder_d == 0) thunder_t = 80;
}

static void sfx_b(short kind, short t, u16 per)
{
    sfx_b_t = 0; sfx_b_kind = kind; sfx_b_per = per; sfx_b_t = t;
}
static void sfx_explo(short t) { if (t > sfx_c_t) sfx_c_t = t; }
static void sfx_knack(void) { sfx_click = 3; }
static void sfx_splash(void) { splash_t = 12; }

static void sound_init(void)
{
    PSG_SEL = 7;
    psg_r7 = PSG_SEL;
    psg(7, (u8)((psg_r7 & 0xc0) | 0x1c));   /* Ton A+B, Rauschen C */
    psg(8, 0); psg(9, 0); psg(10, 0);
}
static void music_start(void)
{
    mus_pos = 0; mus_t = 1; mus_vm = mus_vb = 0;
    sfx_b_t = 0; sfx_c_t = 0;
    if (horn_on) { smp_stop(); horn_on = 0; }
    psg(10, 0);
    set_mix(0x1c);
    music_on = 1;
}
static void music_stop(void)
{
    music_on = 0;
    psg(8, 0); psg(9, 0); psg(10, 0);
}

static void sound_off(void)
{
    smp_stop(); horn_on = 0; cur_mix = 0xff;
    psg(8, 0); psg(9, 0); psg(10, 0);
    psg(7, (u8)((psg_r7 & 0xc0) | 0x3f));
}

/* ---------------- Grafik-Grundroutinen ---------------- */
static void plot(u8 *scr, short x, short y, short c)
{
    u16 *p = (u16 *)(scr + y * 160 + ((x >> 4) << 3));
    u16 bit = (u16)(0x8000 >> (x & 15));
    short k;
    for (k = 0; k < 4; k++) {
        if (c & (1 << k)) p[k] |= bit; else p[k] &= (u16)~bit;
    }
}

static void put_char(u8 *scr, short cx, short y, u8 ch, short fg, short bg)
{
    u8 *base = scr + y * 160 + ((cx >> 1) << 3) + (cx & 1);
    const u8 *f = font8[ch];
    u8 fm0 = (fg & 1) ? 0xff : 0, fm1 = (fg & 2) ? 0xff : 0, fm2 = (fg & 4) ? 0xff : 0, fm3 = (fg & 8) ? 0xff : 0;
    short r;
    if (bg < 0) {
        for (r = 0; r < 8; r++, base += 160) {
            u8 b = f[r], nb = (u8)~b;
            base[0] = (u8)((base[0] & nb) | (b & fm0));
            base[2] = (u8)((base[2] & nb) | (b & fm1));
            base[4] = (u8)((base[4] & nb) | (b & fm2));
            base[6] = (u8)((base[6] & nb) | (b & fm3));
        }
    } else {
        u8 bm0 = (bg & 1) ? 0xff : 0, bm1 = (bg & 2) ? 0xff : 0, bm2 = (bg & 4) ? 0xff : 0, bm3 = (bg & 8) ? 0xff : 0;
        for (r = 0; r < 8; r++, base += 160) {
            u8 b = f[r], nb = (u8)~b;
            base[0] = (u8)((b & fm0) | (nb & bm0));
            base[2] = (u8)((b & fm1) | (nb & bm1));
            base[4] = (u8)((b & fm2) | (nb & bm2));
            base[6] = (u8)((b & fm3) | (nb & bm3));
        }
    }
}

static void put_text(u8 *scr, short cx, short y, const char *s, short fg, short bg)
{
    while (*s) put_char(scr, cx++, y, (u8)*s++, fg, bg);
}

static void put_big(u8 *scr, short x, short y, const char *s, short sx, short sy, short c, short c2)
{
    while (*s) {
        const u8 *f = font8[(u8)*s++];
        short r, b, i, j;
        for (r = 0; r < 8; r++)
            for (b = 0; b < 8; b++)
                if (f[r] & (0x80 >> b))
                    for (j = 0; j < sy; j++)
                        for (i = 0; i < sx; i++)
                            plot(scr, x + b * sx + i, y + r * sy + j, (r >= 4) ? c2 : c);
        x += 8 * sx;
    }
}

/* Banderole: Band um 20 Grad gekippt (steigt nach rechts an), Schrift darauf, Groesse 1,5.
   Abgetastet in halben Schriftpixeln: X = x0 + (U*180 + V*66)/256, Y = y0 + (V*180 - U*66)/256
   (180/256 = 0,75*cos20, 66/256 = 0,75*sin20) */
static void put_band(u8 *scr, short x0, short y0, const char *t, short cb, short ce, short ct)
{
    short n = 0, U, V;
    while (t[n]) n++;
    for (U = -6; U < n * 16 + 6; U++)
        for (V = -5; V < 21; V++) {
            short X = x0 + (short)((U * 180L + V * 66L) >> 8), Y = y0 + (short)((V * 180L - U * 66L) >> 8);
            short c = (V < -3 || V > 18) ? ce : cb;
            if (U >= 0 && U < n * 16 && V >= 0 && V < 16) {
                const u8 *f = font8[(u8)t[U >> 4]];
                if (f[V >> 1] & (0x80 >> ((U >> 1) & 7))) c = ct;
            }
            plot(scr, X, Y, c);
        }
}

static void fill_rect(u8 *scr, short x, short y, short w, short h, short c)
{
    short i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) plot(scr, x + i, y + j, c);
}

static void num_str(char *buf, u32 v, short digits)
{
    static const u32 p10[] = {1, 10, 100, 1000, 10000, 100000, 1000000, 10000000};
    short i;
    for (i = 0; i < digits; i++) {
        u32 p = p10[digits - 1 - i];
        char c = '0';
        while (v >= p) { v -= p; c++; }
        if (c > '9') c = '9';
        buf[i] = c;
    }
    buf[digits] = 0;
}

/* Sprite mit Maske zeichnen, Clipping am Spielfeld */
static u8 dirty[2][200];
static u8 *cur_dirty;
static short full_clear;
static short tm[8], tmax[8], tshow[8], tavg[8];
static s32 tsum[8];
static u32 tm_vbl;
static short now_lines(void)
{
    u32 v;
    u8 t0, t1;
    do { v = vbl_count; t0 = vbl_ta; t1 = *(volatile u8 *)0xfffffa1f; } while (v != vbl_count);
    return (short)((v - tm_vbl) * 313 + ((((u8)(t0 - t1)) * 163) >> 7));
}
#define TM(i) do { short _t = now_lines(); tm[i] = _t; } while (0)
#ifdef TESTPERF
static short pf_max[4], pf_show[4];
#define PF(k, e) do { short _a = now_lines(); e; _a = now_lines() - _a; if (_a > pf_max[k]) pf_max[k] = _a; } while (0)
#else
#define PF(k, e) e
#endif
static void mark_rows(short y, short h)
{
    if (!cur_dirty) return;
    if (y < 0) { h += y; y = 0; }
    if (y + h > 200) h = 200 - y;
    while (h-- > 0) cur_dirty[y++] = 1;
}

static short spr_ymax = 200;   /* Unterkante fuer Sprites (Wasserlinie beim sinkenden Traeger) */
static void draw_spr(u8 *scr, const u16 *spr, short x, short y)
{
    short W = (short)spr[0], h = (short)spr[1];
    const u16 *d = spr + 3;
    short sh, col, r, i, k, ymax;
    u16 *row;
    if (x <= -(W * 16) || x >= 320) return;
    if (y < PF_TOP) {
        short skip = PF_TOP - y;
        if (skip >= h) return;
        d += skip * W * 5; h -= skip; y = PF_TOP;
    }
    ymax = spr_ymax;
    if (y + h > ymax) { h = ymax - y; if (h <= 0) return; }
    sh = x & 15;
    col = x >> 4;
    mark_rows(y, h);
    row = (u16 *)(scr + y * 160) + col * 4;
    if (col >= 0 && col + W <= 19) { spr_fast(row, d, W, h, sh, 0); return; }
    {   /* teilweise ausserhalb: voll sichtbare Woerter schnell, die Randwoerter einzeln */
        short i0 = col < 0 ? -col : 0, i1 = 19 - col, e;
        if (i1 > W) i1 = W;
        if (i1 > i0) spr_fast(row + (i0 << 2), d + i0 * 5, i1 - i0, h, sh, (short)((W - (i1 - i0)) * 10));
        for (e = 0; e < 2; e++) {
            const u16 *dd;
            u16 *rr;
            i = e ? i1 : i0 - 1;
            if (i < 0 || i >= W || (e && i < i0)) continue;
            dd = d + i * 5; rr = row + (i << 2);
            for (r = 0; r < h; r++, dd += W * 5, rr += 80) {
                short c = col + i;
                u16 m = dd[0], *p = rr;
                if (!m) continue;
                if (sh == 0) {
                    if (c >= 0 && c < 20) {
                        u16 nm = (u16)~m;
                        for (k = 0; k < 4; k++) p[k] = (u16)((p[k] & nm) | dd[k + 1]);
                    }
                } else {
                    u32 mm = ((u32)m << 16) >> sh;
                    if (c >= 0 && c < 20) {
                        u16 nm = (u16)~(mm >> 16);
                        for (k = 0; k < 4; k++)
                            p[k] = (u16)((p[k] & nm) | (u16)(((u32)dd[k + 1] << 16 >> sh) >> 16));
                    }
                    if (c + 1 >= 0 && c + 1 < 20) {
                        u16 nm = (u16)~(u16)mm;
                        for (k = 0; k < 4; k++)
                            p[k + 4] = (u16)((p[k + 4] & nm) | (u16)((u32)dd[k + 1] << 16 >> sh));
                    }
                }
            }
        }
    }
}

/* einfarbiges Sprite (Farbe 9, z. B. Nebel): schnell, angeschnittene Randwoerter entfallen */
static void draw_mono(u8 *scr, const u16 *spr, short x, short y)
{
    short W = (short)spr[0], h = (short)spr[1], col = x >> 4, i0, i1;
    if (x <= -(W * 16) || x >= 320 || y < PF_TOP) return;
    i0 = col < 0 ? -col : 0; i1 = 19 - col; if (i1 > W) i1 = W;
    if (i1 <= i0) return;
    mark_rows(y, h);
    spr_mono((u16 *)(scr + y * 160) + (col + i0) * 4, spr + 3 + i0 * 5, i1 - i0, h, x & 15, (short)((W - (i1 - i0)) * 10));
}

/* ---------------- Gelaende ---------------- */
static s16 camx;
static u8 noise[8192];
static u32 c2p_tab[16];
static u8 colbuf[TERR_H * 16];
static u16 sw[TERR_H][4];

static u8 landlut[T_SNOW + 1][272];
static short land_color(short t, short d, short n)
{
    switch (t) {
    case T_BEACH: return (d < 2) ? 3 : ((n < 4) ? 6 : 3);
    case T_GRASS:
        if (d == 0) return 4;
        if (d < 3) return (n < 5) ? 5 : 4;
        if (d < 8) return (n < 4) ? 6 : 5;
        return (n < 2) ? 8 : 6;
    case T_FOREST:
        if (d < 2) return (n < 6) ? 4 : 5;
        if (d < 7) return (n < 3) ? 14 : 5;
        if (d < 10) return (n < 7) ? 6 : 5;
        return (n < 2) ? 8 : 6;
    case T_SNOW:
        if (d < 3) return (n < 13) ? 9 : 13;
        /* fall through */
    case T_ROCK:
        if (d == 0) return 13;
        if (d < 4) return (n < 5) ? 13 : 7;
        if (d > 5 && (n == 7 || n == 9)) return 8;
        return (n < 3) ? 8 : 7;
    }
    return 6;
}

static COLD void terrain_init_tables(void)
{
    short i, t, d;
    for (t = T_BEACH; t <= T_SNOW; t++) {
        for (d = 0; d < 17; d++)
            for (i = 0; i < 16; i++)
                landlut[t][(d << 4) | i] = (u8)(land_color(t, d, i) << 2);
    }
    for (i = 0; i < 8192; i++) noise[i] = (u8)(rnd() & 15);
    for (i = 0; i < 16; i++)
        c2p_tab[i] = ((u32)(i & 1) << 24) | ((u32)((i >> 1) & 1) << 16) | ((u32)((i >> 2) & 1) << 8) | (u32)((i >> 3) & 1);
}

/* eine Pixelspalte (64 Zeilen) in colbuf eintragen, Schrittweite 16 */
static void fill_column(short x, u8 *col)
{
    short h = hmap[x], t = tmap[x];
    const u8 *nz = noise + (x & 127);
    short top = h > SEA_H ? h : SEA_H;
    short r, a, d, n, c;
    r = 0;
    for (; r < TERR_H - 1 - top; r++) { *col = 0; col += 16; }
    if (t >= T_BEACH && t <= T_SNOW) {
        /* Zeilen zwischen Boden und Meeresspiegel sind Himmel */
        while (r < TERR_H && h - (TERR_H - 1 - r) < 0) { *col = 0; col += 16; r++; }
        land_fill(col, landlut[t], noise + (x & 127) + (r << 7), (short)(h - (TERR_H - 1 - r)), (short)(TERR_H - r));
        if (hcut[x] & 0x40) {   /* Bombenkrater: verbrannter Boden */
            short k;
            for (k = 0; k < 3 && r + k < TERR_H; k++, col += 16)
                *col = (u8)((k == 0 ? ((x & 1) ? 8 : 10) : k == 1 ? (((x + 1) & 3) ? 10 : 6) : 6) << 2);
        }
        return;
    }
    for (; r < TERR_H; r++, col += 16) {
        a = TERR_H - 1 - r;
        d = h - a;
        n = nz[r << 7];
        if (d < 0) {
            c = 0;
            if (a <= SEA_H && (t == T_SEA || t == T_DECK || t == T_ISLAND || t == T_BRIDGE)) {
                if (t == T_BRIDGE && a < SEA_H - 1 && ((x & 31) < 4)) c = 7;
                else if (a == SEA_H) c = ((x + (x >> 3)) & 7) < 5 ? 2 : 9;
                else if (a == SEA_H - 1) c = (x & 3) ? 1 : 2;
                else c = (n == 3) ? 2 : 1;
            } else if (t == T_BRIDGE && d >= -3 && ((x + a) & 3) == 0) c = 8;
            *col = (u8)(c << 2);
            continue;
        }
        if ((hcut[x] & 0x40) && d < 3 && (t == T_CITY || t == T_BASE)) {   /* Bombenkrater */
            c = d == 0 ? ((x & 1) ? 8 : 10) : d == 1 ? 10 : 6;
            *col = (u8)(c << 2);
            continue;
        }
        switch (t) {
        case T_SEA: c = (a <= SEA_H) ? ((n < 3) ? 3 : 1) : 3; break;
        case T_BEACH: c = (d < 2) ? 3 : ((n < 4) ? 6 : 3); break;
        case T_GRASS:
            if (d == 0) c = 4;
            else if (d < 3) c = (n < 5) ? 5 : 4;
            else if (d < 8) c = (n < 4) ? 6 : 5;
            else c = (n < 2) ? 8 : 6;
            break;
        case T_FOREST:
            if (d < 2) c = (n < 6) ? 4 : 5;
            else if (d < 7) c = (n < 3) ? 14 : 5;
            else if (d < 10) c = (n < 7) ? 6 : 5;
            else c = (n < 2) ? 8 : 6;
            break;
        case T_SNOW:
            if (d < 3) { c = (n < 13) ? 9 : 13; break; }
            /* fall through */
        case T_ROCK:
            if (d == 0) c = 13;
            else if (d < 4) c = (n < 5) ? 13 : 7;
            else if (((a + (x >> 2)) & 7) == 0) c = 8;
            else c = (n < 3) ? 8 : 7;
            break;
        case T_DECK: {
            short cut = hcut[x] & 15;
            if (a < SEA_H) c = (a == SEA_H - 1) ? ((x & 3) ? 1 : 2) : ((n == 3) ? 2 : 1);
            else if (a == SEA_H && cut) c = ((x + (x >> 3)) & 7) < 5 ? 2 : 9;
            else if (a <= SEA_H + cut) c = 0;
            else if ((hcut[x] & 0x80) && d < 4) c = (n < 3) ? 11 : (n < 5 ? 12 : 10);
            else if (d == 0) c = ((x & 15) < 7) ? 9 : 8;
            else if (d == 1) c = 13;
            else if (a <= SEA_H + 1 + cut) c = 11;
            else if (d == 3 && (x & 7) == 3) c = 10;
            else c = 15;
            break;
        }
        case T_ISLAND:
            if (d < 2) c = 8;
            else if (a < SEA_H) c = (a == SEA_H - 1) ? ((x & 3) ? 1 : 2) : ((n == 3) ? 2 : 1);
            else if (a <= SEA_H + 1) c = 11;
            else if (a <= 18) c = 15;
            else if (a == 19) c = 13;
            else if ((d & 3) == 2 && (x & 3) != 0) c = 2;
            else c = 13;
            break;
        case T_PAD:
            if (hcut[x] & 0x80) {   /* Krater nach Explosion der Tankstelle */
                if (d == 0) c = ((x * 5) & 7) < 3 ? 12 : 10;
                else if (d < 3) c = ((x + d) & 3) ? 10 : 8;
                else c = (n < 3) ? 8 : 6;
                break;
            }
            if (d == 0) c = ((x >> 3) & 1) ? 9 : 11;
            else if (d < 3) c = 13;
            else c = (n < 3) ? 8 : 6;
            break;
        case T_BASE:
            if (d < 2) c = ((x & 15) == 0) ? 10 : 8;
            else if (d < 4) c = 13;
            else c = (n < 3) ? 8 : 6;
            break;
        case T_CITY:   /* Gehweg, Strasse mit Mittelstreifen, darunter Erde */
            if (d == 0) c = 13;
            else if (d < 4) c = (d == 2 && (x & 15) < 6) ? 9 : 8;
            else c = (n < 3) ? 6 : 7;
            break;
        case T_BRIDGE:
            if (d < 2) c = (d == 0) ? 13 : 8;
            else if (d < 4 && ((x + a) & 3) == 0) c = 8;
            else if ((x & 31) < 4) c = 7;
            else if (a < SEA_H) c = (a == SEA_H - 1) ? ((x & 3) ? 1 : 2) : ((n == 3) ? 2 : 1);
            else if (a == SEA_H) c = ((x + (x >> 3)) & 7) < 5 ? 2 : 9;
            else c = 0;
            break;
        default: c = 6;
        }
        *col = (u8)(c << 2);
    }
}

/* Stufe 0: Streifen j berechnen und in Bitplanes packen */
static u8 slottop[RING];
static short strip_top, strip_r0;
static void strip_pixels(short j)
{
    short i, mh = SEA_H;
    short x0 = j * 16;
    for (i = 0; i < 16; i++) {
        short h = hmap[x0 + i];
        if (h > mh) mh = h;
        fill_column(x0 + i, colbuf + i);
    }
    strip_top = TERR_H - 1 - (mh + 4);
    if (strip_top < 0) strip_top = 0;
    c2p_rows(colbuf + strip_top * 16, &sw[strip_top][0], c2p_tab, (short)(TERR_H - strip_top));
    for (i = 0; i < strip_top; i++) { sw[i][0] = sw[i][1] = sw[i][2] = sw[i][3] = 0; }
    i = (short)(j % RING);
    strip_r0 = strip_top < slottop[i] ? strip_top : slottop[i];
}

static void strip_version(short j, short s)
{
    short slot = (short)(j % RING), slotp = (short)((j + RING - 1) % RING);
    short r0 = strip_r0, rows = TERR_H - strip_r0;
    if (s == 0) sv_copy(&sw[r0][0], &vbuf[0][r0][slot * 4], rows);
    else sv_shift(&sw[r0][0], &vbuf[s][r0][slot * 4], &vbuf[s][r0][slotp * 4], (short)(s * 2), rows);
    if (s == 7) {
        slottop[slot] = (u8)strip_top;
        if (strip_top < slottop[slotp]) slottop[slotp] = (u8)strip_top;
    }
}

static short ready_upto, job_stage;
static void terrain_step(void)
{
    if (job_stage == 0) strip_pixels(ready_upto + 1);
    else strip_version(ready_upto + 1, job_stage - 1);
    if (++job_stage == 9) { job_stage = 0; ready_upto++; }
}

/* Neuaufbau geaenderter Streifen (Bruecke, Traeger) verteilt auf mehrere Bilder,
   von links nach rechts; zum Schluss den Ueberlauf des Folgestreifens nachtragen */
static short rg_active, rg_j, rg_b, rg_stage, rg_rate = 0, rg_r0, rg_back = 32767;
static u16 sv_save[TERR_H][4];
/* Ueberlauf des unveraenderten Folgestreifens j in Fassung k nachtragen (Slot j bleibt) */
static void rg_fix_version(short j, short k)
{
    short slot = (short)(j % RING), slotp = (short)((j + RING - 1) % RING), r, r0 = rg_r0;
    for (r = r0; r < TERR_H; r++) {
        u16 *p = &vbuf[k][r][slot * 4];
        sv_save[r][0] = p[0]; sv_save[r][1] = p[1]; sv_save[r][2] = p[2]; sv_save[r][3] = p[3];
    }
    sv_shift(&sw[r0][0], &vbuf[k][r0][slot * 4], &vbuf[k][r0][slotp * 4], (short)(k * 2), (short)(TERR_H - r0));
    for (r = r0; r < TERR_H; r++) {
        u16 *p = &vbuf[k][r][slot * 4], *q = &vbuf[k][r][(slot + RING) * 4];
        p[0] = q[0] = sv_save[r][0]; p[1] = q[1] = sv_save[r][1];
        p[2] = q[2] = sv_save[r][2]; p[3] = q[3] = sv_save[r][3];
    }
}
/* Fassung k (>0) eines neu aufgebauten Streifens j schreiben, ohne Luecke:
   die rechten 2k Pixel von Slot j (Ueberlauf von Streifen j+1) bleiben erhalten,
   im Vorgaenger-Slot wird der alte Ueberlauf von j ersetzt statt verodert.
   Aeltester Ringstreifen: Vorgaenger-Slot gehoert dem neuesten Streifen, bleibt unberuehrt. */
static u16 rg_keep[TERR_H][4];
static void rg_version(short j, short k)
{
    short slot = (short)(j % RING), slotp = (short)((j + RING - 1) % RING), r, q, r0 = strip_r0;
    short oldest = (j == ready_upto - RING + 1);
    u16 m = (u16)((1 << (k * 2)) - 1);
    for (r = r0; r < TERR_H; r++) {
        u16 *a = &vbuf[k][r][slot * 4], *b = &vbuf[k][r][slotp * 4];
        for (q = 0; q < 4; q++) {
            rg_keep[r][q] = a[q] & m;
            if (oldest) sv_save[r][q] = b[q];
            else { b[q] &= (u16)~m; b[q + RING * 4] &= (u16)~m; }
        }
    }
    strip_version(j, k);
    for (r = r0; r < TERR_H; r++) {
        u16 *a = &vbuf[k][r][slot * 4], *b = &vbuf[k][r][slotp * 4];
        for (q = 0; q < 4; q++) {
            a[q] |= rg_keep[r][q]; a[q + RING * 4] |= rg_keep[r][q];
            if (oldest) { b[q] = sv_save[r][q]; b[q + RING * 4] = sv_save[r][q]; }
        }
    }
}
/* ein Teilschritt; nur aufrufen, wenn kein normaler Streifen halb fertig ist (job_stage == 0).
   Stufen: 0 Pixel, 1..8 Fassungen; nach dem letzten Streifen 10 Pixel des Folgestreifens, 11..17 Ueberlauf */
static void rg_step(void)
{
    if (rg_stage == 0) {
        if (rg_back < rg_j) { rg_j = rg_back; rg_back = 32767; }
        if (rg_j < ready_upto - RING + 1) rg_j = ready_upto - RING + 1;
        if (rg_j > rg_b || rg_j > ready_upto) {
            rg_active = 0; rg_rate = 0;   /* Ueberlauf des Folgestreifens blieb erhalten */
            return;
        }
        strip_pixels(rg_j);   /* setzt strip_r0 auch fuer den alten Inhalt des Slots */
        rg_stage = 1;
        return;
    }
    if (rg_stage >= 11) {
        if (rg_j > ready_upto) { rg_stage = 0; if (rg_back == 32767) { rg_active = 0; rg_rate = 0; } return; }
        rg_fix_version(rg_j, (short)(rg_stage - 10));
        if (++rg_stage == 18) { rg_stage = 0; if (rg_back == 32767) { rg_active = 0; rg_rate = 0; } }
        return;
    }
    if (rg_stage == 1) strip_version(rg_j, 0);
    else rg_version(rg_j, (short)(rg_stage - 1));
    if (++rg_stage == 9) { rg_stage = 0; rg_j++; }
}
static void rg_request(short xa, short xb)
{
    short a = (short)((xa >> 4) - 1), b = (short)((xb >> 4) + 1);
    if (rg_active) {   /* laufenden Auftrag erweitern; Ruecksprung erst zwischen zwei Streifen */
        if (b > rg_b) rg_b = b;
        if (a < rg_j) { if (rg_stage == 0) rg_j = a; else if (a < rg_back) rg_back = a; }
    } else { rg_active = 1; rg_j = a; rg_b = b; rg_stage = 0; rg_back = 32767; }
}

static short now_lines(void);
static void terrain_work(short limit)
{
    short c = camx >> 4, n = 0;
    while (ready_upto < c + 20) { if (rg_stage) rg_step(); else terrain_step(); }
    /* Neuaufbau hat im Zeitbudget Vorrang vor dem Vorausfuellen; rg_rate erzwingt Mindestschritte */
    while (rg_active && n < rg_rate) { if (job_stage) terrain_step(); else rg_step(); n++; }
    while (limit && now_lines() < limit) {
        if (rg_stage || (rg_active && !job_stage)) rg_step();
        else if (ready_upto < c + RING - 1) terrain_step();
        else break;
    }
}

static short ground_y(short wx)
{
    short h;
    if (wx < 0) wx = 0;
    if (wx >= LEVEL_PX) wx = LEVEL_PX - 1;
    h = hmap[wx];
    if (tmap[wx] == T_SEA && h < SEA_H) h = SEA_H;
    return 199 - h;
}

/* ---------------- Level-Erzeugung ---------------- */
typedef struct { s16 type, x; } spawn_t;
#define MAXSPAWN 240
static spawn_t spawns[MAXSPAWN];
static short nspawn, next_spawn;
static short level, harbour, sub_seen;
static short battle, ecar_lv, ecar_alive, battle_msg, car_ehit;   /* Level 8/15: Seeschlacht, 12/15: feindlicher Traeger */
static short att_st, att_x, att_t, att_done;   /* Tankwart: 1 hin, 2 uebergeben, 3 zurueck */
static short hcur;
static short pad_x0, pad_x1, goal_x0, goal_x1, deck_x0, deck_x1;
static short depot_x, depot_ok;   /* eigene Tankstelle links der Landebahn */

static void add_spawn(short type, short x)
{
    if (nspawn < MAXSPAWN) { spawns[nspawn].type = type; spawns[nspawn].x = x; nspawn++; }
}

static void set_range(short x0, short x1, short t, short h)
{
    short x;
    for (x = x0; x < x1; x++) { hmap[x] = (u8)h; tmap[x] = (u8)t; }
}

static void gen_land(short x0, short x1, short t, short hmin, short hmax, short step)
{
    short x = x0;
    while (x < x1) {
        short len = step + rndr(step);
        short target = hmin + rndr(hmax - hmin + 1);
        short i;
        if (x + len > x1) len = x1 - x;
        for (i = 0; i < len; i++) {
            short h = hcur + (short)((s32)(target - hcur) * i / len);
            hmap[x + i] = (u8)h;
            tmap[x + i] = (u8)t;
        }
        hcur = target;
        x += len;
    }
}

static void smooth(short x0, short x1)
{
    short x;
    for (x = x0 + 1; x < x1 - 1; x++)
        hmap[x] = (u8)((hmap[x - 1] + 2 * hmap[x] + hmap[x + 1] + 2) >> 2);
}

static void place_objects(short x0, short x1, short type, short every)
{
    short x = x0 + rndr(every);
    while (x < x1 - 24) {
        add_spawn(type, x);
        x += every - every / 3 + rndr(every);
    }
}

/* Traeger, 200 Pixel: Landebereich hinten, schlanke Insel, geparkte Harrier, Sprungschanze am Bug */
static void carrier(short x0)
{
    short i;
    set_range(x0, x0 + 200, T_DECK, 19);
    for (i = 0; i < 200; i++) hcut[x0 + i] = 0;
    for (i = 0; i < 6; i++) hcut[x0 + i] = (u8)(3 - i / 2);          /* Heck */
    for (i = 168; i < 200; i++) hcut[x0 + i] = (u8)((i - 166) / 3);  /* schraeger Bug */
    for (i = 182; i < 200; i++) hmap[x0 + i] = (u8)(19 + (i - 182) / 6);  /* Schanze */
    set_range(x0 + 100, x0 + 103, T_ISLAND, 31);
    set_range(x0 + 103, x0 + 112, T_ISLAND, 36);
    set_range(x0 + 112, x0 + 114, T_ISLAND, 33);
    add_spawn(O_MAST, x0 + 99);
    add_spawn(O_PARKED, x0 + 118);
    add_spawn(O_PARKED, x0 + 150);
    add_spawn(O_CGUN, x0 + 16);
}

static void sort_spawns(void)
{
    short i, j;
    for (i = 1; i < nspawn; i++) {
        spawn_t t = spawns[i];
        j = i - 1;
        while (j >= 0 && spawns[j].x > t.x) { spawns[j + 1] = spawns[j]; j--; }
        spawns[j + 1] = t;
    }
}

/* Platz fuer ein U-Boot, nicht direkt neben einem Schiff (sonst verdeckt es das Schiff) */
static COLD short sub_spot(short x0, short range)
{
    short n, k, x = x0;
    for (n = 0; n < 12; n++) {
        x = x0 + rndr(range);
        for (k = 0; k < nspawn; k++)
            if ((spawns[k].type == O_SHIP || spawns[k].type == O_CRUISER || spawns[k].type == O_SUB) && spawns[k].x > x - 90 && spawns[k].x < x + 60) break;
        if (k == nspawn) break;
    }
    return x;
}
static COLD void gen_level(void)
{
    short x, k, d = level;
    short dens = d > 4 ? 4 : d;
    rnd_state = (u16)(0x1234 + level * 1417);
    nspawn = 0; next_spawn = 0;
    for (x = 0; x < LEVEL_PX + 32; x++) hcut[x] = 0;
    /* Start: Meer mit Traeger */
    set_range(0, 1280, T_SEA, 3);
    deck_x0 = 16; deck_x1 = 216;
    carrier(16);
    place_objects(380, 1280, O_SHIP, 300 - dens * 30);
    add_spawn(O_CRUISER, 760);            /* feindlicher Zerstoerer */
    if (level >= 3) add_spawn(O_CRUISER, 1120);
    if (level >= 3) {   /* U-Boote: tauchen auf, feuern Boden-Luft-Raketen, tauchen wieder ab */
        add_spawn(O_SUB, sub_spot(560, 300));
        if (level >= 5) add_spawn(O_SUB, sub_spot(880, 200));
    }
    /* Kueste */
    hcur = 3;
    gen_land(1280, 1360, T_BEACH, 10, 16, 30);
    /* Ebene */
    gen_land(1360, 1840, T_GRASS, 12, 26, 40);
    place_objects(1400, 1840, O_TANK, 170 - dens * 20);
    place_objects(1420, 1840, O_JEEP, 240 - dens * 25);
    place_objects(1460, 1840, O_FLAK, 300 - dens * 40);
    /* Waldhuegel */
    gen_land(1840, 2240, T_FOREST, 18, 38, 32);
    place_objects(1860, 2240, O_FLAK, 220 - dens * 30);
    place_objects(1890, 2240, O_TANK, 260 - dens * 30);
    place_objects(1940, 2240, O_LAUNCHER, 260 - dens * 30);
    place_objects(1540, 1840, O_LAUNCHER, 300 - dens * 30);
    /* Gebirge */
    gen_land(2240, 2340, T_ROCK, 36, 48, 30);
    gen_land(2340, 2460, T_SNOW, 52, 60, 30);
    add_spawn(O_RADAR, 2390);
    gen_land(2460, 2590, T_ROCK, 30, 46, 30);
    add_spawn(O_FLAK, 2520);
    /* Vorgeschobene Basis zum Auftanken */
    gen_land(2590, 2640, T_GRASS, 16, 22, 30);
    gen_land(2640, 2652, T_GRASS, 16, 16, 12);
    hcur = 16;
    set_range(2652, 2696, T_GRASS, 16);
    depot_x = 2656; depot_ok = 1;
    add_spawn(O_DEPOT, depot_x);
    pad_x0 = 2696; pad_x1 = 2800;
    set_range(2696, 2800, T_PAD, 16);
    gen_land(2800, 2840, T_GRASS, 16, 22, 20);
    /* Feindliche Stellung */
    gen_land(2840, 3240, T_BASE, (short)hcur, (short)hcur, 400);
    for (x = 2860; x < 3220; x += 44 - dens * 3) {
        short k = rndr(4);
        add_spawn(k == 0 ? O_BUNKER : k == 1 ? O_FUEL : k == 2 ? O_FLAK : O_RADAR, x);
    }
    /* Fluss mit Bruecke */
    gen_land(3240, 3276, T_GRASS, 14, 18, 36);
    gen_land(3276, 3300, T_GRASS, 16, 16, 24);
    set_range(3300, 3320, T_GRASS, 16);       /* Ufer auf Brueckenhoehe */
    set_range(3320, 3500, T_BRIDGE, 16);      /* Fluss darunter */
    set_range(3500, 3524, T_GRASS, 16);
    hcur = 16;
    add_spawn(O_TANK, 3282);
    add_spawn(O_JEEP, 3380);
    add_spawn(O_TANK, 3440);
    /* Huegel und Wald */
    gen_land(3524, 3940, T_FOREST, 16, 40, 36);
    place_objects(3540, 3940, O_FLAK, 200 - dens * 25);
    place_objects(3600, 3940, O_LAUNCHER, 220 - dens * 25);
    place_objects(3560, 3940, O_TANK, 200 - dens * 25);
    /* zweites Gebirge */
    gen_land(3940, 4040, T_ROCK, 40, 54, 30);
    gen_land(4040, 4140, T_SNOW, 56, 62, 26);
    add_spawn(O_RADAR, 4090);
    gen_land(4140, 4240, T_ROCK, 26, 40, 30);
    gen_land(4240, 4296, T_GRASS, 12, 12, 28);
    hcur = 12;
    harbour = (level & 3) == 3; sub_seen = 0;
    if (harbour) {     /* Level 3, 7, ...: Hafen mit Kneipenviertel, Lagerhaeusern, Kraenen und Passanten */
        set_range(4296, 4620, T_CITY, 12);
        /* Rotlichtviertel: vor den Kneipen stehen Frauen unter den Laternen (Art 1),
           Matrosen schlendern umher (Art 2), dazu eine rosa Katze (Art 3); Art steckt in x & 3 */
        n_pub = 0;
        for (x = 4300; x < 4520; x += 38 + rndr(8)) {
            add_spawn(O_HOUSE, x);
            if ((x >> 4) % 3 != 0) {
                if (n_pub < 12) pub_x[n_pub++] = x;
                add_spawn(O_CIVIL, (short)(((x + 1) & ~3) | 1));
                if (rndr(2)) add_spawn(O_CIVIL, (short)(((x + 27) & ~3) | 1));
            }
        }
        add_spawn(O_HOUSE, 4554);
        add_spawn(O_HOUSE, 4592);
        for (k = 0; k < 3 + dens; k++) add_spawn(O_CIVIL, (short)(((4304 + rndr(240)) & ~3) | 2));
        add_spawn(O_CIVIL, (short)(((4330 + rndr(160)) & ~3) | 3));
        place_objects(4310, 4600, O_JEEP, 140 - dens * 10);
        place_objects(4330, 4600, O_FLAK, 170 - dens * 15);
    } else if (level & 1) {   /* ungerade Level: Stadt mit Haeusern und Hochhaeusern */
        set_range(4296, 4524, T_CITY, 12);
        for (x = 4300; x < 4500; ) {
            short k = rndr(5);
            if (k < 2) { add_spawn(O_TOWER, x); x += 24 + rndr(10); }
            else { add_spawn(O_HOUSE, x); x += 28 + rndr(12); }
        }
        place_objects(4310, 4520, O_JEEP, 120 - dens * 10);
        place_objects(4320, 4520, O_TANK, 160 - dens * 15);
        place_objects(4330, 4520, O_FLAK, 140 - dens * 15);
    } else {           /* gerade Level: Palast (2, 6, ...) oder Burg (4, 8, ...) auf ebenem Gelaende */
        set_range(4296, 4524, T_GRASS, 12);
        add_spawn(((level >> 1) & 1) ? O_PALACE : O_CASTLE, 4350);
        add_spawn(O_FLAK, 4310);
        add_spawn(O_FLAK, 4480);
        add_spawn(O_TANK, 4300);
        add_spawn(O_JEEP, 4470);
        place_objects(4320, 4520, O_TANK, 220 - dens * 20);
    }
    add_spawn(O_LAUNCHER, 4250);
    if (!harbour) {
        gen_land(4524, 4540, T_GRASS, 10, 12, 16);
        /* Kueste und Meer, Ziel: eigener Traeger */
        gen_land(4540, 4620, T_BEACH, 6, 10, 40);
    }
    for (x = 4620; x < LEVEL_PX + 32; x++) { hmap[x] = 3; tmap[x] = T_SEA; }
    battle = (level == 8 || level == 15); ecar_lv = (level == 12 || level == 15); ecar_alive = ecar_lv;
    if (level == 8) {          /* Seeschlacht vor dem eigenen Traeger */
        add_spawn(O_SHIP, 4680); add_spawn(O_CRUISER, 4760); add_spawn(O_SHIP, 4860);
        add_spawn(O_CRUISER, 4950); add_spawn(O_SHIP, 5050); add_spawn(O_CRUISER, 5120);
    } else if (level == 12) {  /* feindlicher Traeger vor dem eigenen */
        add_spawn(O_SHIP, 4680); add_spawn(O_SHIP, 4770);
        add_spawn(O_ECAR, 4850); add_spawn(O_SHIP, 5090);
    } else if (level == 15) {  /* beides zusammen */
        add_spawn(O_SHIP, 4650); add_spawn(O_CRUISER, 4720);
        add_spawn(O_ECAR, 4820);
        add_spawn(O_CRUISER, 5000); add_spawn(O_SHIP, 5070); add_spawn(O_CRUISER, 5130);
    } else place_objects(4640, 5040, O_SHIP, 220 - dens * 30);
    if (level >= 3) add_spawn(O_SUB, sub_spot(ecar_lv ? 4630 : 4660, ecar_lv ? 150 : 300));
    goal_x0 = LEVEL_PX - 224; goal_x1 = goal_x0 + 200;
    carrier(goal_x0);
    /* kleine Bodenwellen glaetten, Kanten zu Traegern/Pad bleiben */
    smooth(1280, 2690);
    smooth(2770, 3290);
    smooth(3530, 4620);
    sort_spawns();
}

/* ---------------- Objekte ---------------- */
typedef struct {
    s16 type, x, y, vx, vy, t, hp, w, h, fx, fy;
    const u16 *spr;
} obj_t;
#define MAXOBJ 56
static obj_t objs[MAXOBJ];

static const u16 *spr_of(short type)
{
    switch (type) {
    case O_TANK: return spr_tank;
    case O_FLAK: return spr_flak;
    case O_RADAR: return spr_radar;
    case O_FUEL: return spr_fuel;
    case O_BUNKER: return spr_bunker;
    case O_SHIP: return spr_ship;
    case O_JET: return spr_jet;
    case O_HELI: return spr_heli;
    case O_MISSILE: return spr_missile;
    case O_SHELL: return spr_shell;
    case O_BOMB: return spr_bomb;
    case O_BULLET: return spr_bullet;
    case O_STAR: return spr_star;
    case O_LAUNCHER: return spr_launcher;
    case O_CRUISER: return spr_cruiser;
    case O_GMISSILE: return spr_gmis_l;
    case O_SMOKE: return spr_smoke;
    case O_MAST: return spr_mast;
    case O_PARKED: return spr_harrier_p;
    case O_JEEP: return spr_jeep;
    case O_HOUSE: return spr_house0;
    case O_TOWER: return spr_tower0;
    case O_PALACE: return spr_pal_palas;
    case O_CASTLE: return spr_cas_keep;
    case O_RUIN: return spr_ruin0;
    case O_DEPOT: return spr_depot;
    case O_SPLASH: return spr_splash0;
    case O_WHALE: return spr_whale;
    case O_SUB: return spr_sub;
    case O_CGUN: return spr_cgun;
    case O_FSHOT: return spr_shell;
    case O_CIVIL: return spr_sailor0;
    case O_ECAR: return spr_ecar;
    case O_ALLY: return spr_ally_l;
    case O_DEBRIS: return spr_debris;
    case O_CHUTE: return spr_pilot;
    case O_AMINE: return spr_amine0;
    default: return spr_explo0;
    }
}

static obj_t *new_obj(short type, short x, short y)
{
    short i;
    for (i = 0; i < MAXOBJ; i++) {
        obj_t *o = &objs[i];
        if (o->type == O_NONE) {
            o->type = type; o->x = x; o->y = y; o->vx = o->vy = 0; o->t = 0; o->hp = 1;
            o->fx = o->fy = 0;
            o->spr = spr_of(type);
            o->w = (short)o->spr[2]; o->h = (short)o->spr[1];
            return o;
        }
    }
    return 0;
}

static short is_ground(short t) { return t >= O_TANK && t <= O_CRUISER; }
static short is_enemy(short t) { return (t >= O_TANK && t <= O_GMISSILE) || t == O_ECAR; }

/* ---------------- Spielzustand ---------------- */
static s16 pwx, px, py, pdesired, speed;
static s16 vel, pacc;  /* Tempo in 1/8 Pixel je Bild (= Stufe * 16) */
static void vel_cat(void) { speed = (s16)(vel < 0 ? -1 : vel == 0 ? 0 : vel <= 16 ? 1 : 2); }
static s16 fuel, bombs, ammo, lives;
static u32 score, next_bonus;
/* Bestenliste */
typedef struct { u32 score; char name[4]; } hs_t;
static hs_t hs[5] = { {8000, "JET"}, {6000, "AV8"}, {4000, "ST "}, {2500, "YM "}, {1000, "MFP"} };
static short hs_changed;
static const char hs_file[] = "HARRIER.HI";
#define hiscore (hs[0].score)
static s16 pstate, ptimer, invul, firecool, bombcool, hud_dirty, msg_timer;
static const char *msg;
static s16 air_timer;
static u32 frame;

#define FUEL_MAX 6000
#define BOMBS_MAX 30
#define AMMO_MAX 240
enum { P_DECK, P_FLY, P_LANDED, P_CRASH, P_DONE, P_OVER };

static void show_msg(const char *m, short t) { msg = m; msg_timer = t; }

static void reset_terrain(void)
{
    ready_upto = (short)((camx >> 4) - 1);
    job_stage = 0;
    rg_active = 0; rg_stage = 0; rg_rate = 0;
    { short k; for (k = 0; k < RING; k++) slottop[k] = 0; }
    terrain_work(0);
}

static void hud_invalidate(void);
static COLD void set_weather(void);
static short car_hits[2], car_sink, car_sink_t, car_smk[2][4], car_ph, car_k, car_ng;
static COLD void start_level(void)
{
    short i;
    gen_level();
    att_st = att_done = 0;
    for (i = 0; i < MAXOBJ; i++) objs[i].type = O_NONE;
    camx = 0;
    pwx = 48; px = 48; pdesired = 48;
    py = (short)(ground_y(60) - 12);
    speed = 0; vel = 0; pacc = 0;
    fuel = FUEL_MAX; bombs = BOMBS_MAX; ammo = AMMO_MAX;
    pstate = P_DECK; invul = 0;
    air_timer = 250;
#ifdef TESTSTART
    camx = (TESTSTART - 100) & ~15; pwx = TESTSTART; px = pwx - camx; pdesired = px; py = 60; pstate = P_FLY; vel = TESTSPEED * 16; vel_cat();
#endif
    reset_terrain();
    hud_dirty = 2;
    hud_invalidate();
    full_clear = 2;
    set_weather();
    car_hits[0] = car_hits[1] = 0; car_sink = 0; car_ph = 0; car_ehit = 0; battle_msg = 0;
#ifdef TESTINVUL
    invul = 30000;
#endif
    if (level <= 1) show_msg("STEIGEN, DANN NACH RECHTS!", 150);
    else {
        static char lm[10];
        short k = 6;
        lm[0] = 'L'; lm[1] = 'E'; lm[2] = 'V'; lm[3] = 'E'; lm[4] = 'L'; lm[5] = ' ';
        if (level >= 10) lm[k++] = (char)('0' + level / 10);
        lm[k++] = (char)('0' + level % 10); lm[k] = 0;
        show_msg(lm, 75);
    }
}

static void respawn(void)
{
    py = 40; vel = 16; vel_cat(); invul = 100;
    fuel = FUEL_MAX; pstate = P_FLY;
    if (bombs < 6) bombs = 6;
    if (ammo < 100) ammo = 100;
    hud_dirty = 2;
}

static void explode_at(short x, short y, short big)
{
    obj_t *o = new_obj(O_EXPLO, x, y);
    if (o) o->t = 0;
    if (big) {
        o = new_obj(O_EXPLO, x + 8, y - 6); if (o) o->t = -4;
        o = new_obj(O_EXPLO, x - 6, y - 2); if (o) o->t = -8;
    }
    sfx_explo(big ? 60 : 36);
}

static COLD void kill_obj(obj_t *o)
{
    static const short pts[] = {0, 100, 150, 300, 200, 250, 300, 150, 100, 100, 250, 2000, 2000, 1000, 1000, 200, 150, 50, 50};
    if (o->type <= O_GMISSILE) score += pts[o->type];
    explode_at(o->x + o->w / 2 - 8, o->y + o->h / 2 - 8, o->type == O_FUEL || o->type == O_SHIP || o->type == O_AMINE || o->type == O_CRUISER);
    if ((o->type == O_JET || o->type == O_HELI) && rndr(CHUTE_ODDS) == 0) {
        /* Pilot steigt aus */
        short x = o->x + o->w / 2 - 2, y = o->y;
        obj_t *c;
        o->type = O_NONE;
        c = new_obj(O_CHUTE, x, y);
        if (c) { c->t = 0; c->vy = -2; }
        hud_dirty = 2;
        return;
    }
    if (o->type == O_HOUSE || o->type == O_TOWER) {   /* Gebaeude: Truemmerhaufen bleibt */
        short x = o->x + o->w / 2 - 12, y = o->y + o->h - 4;
        obj_t *r;
        if (o->type == O_TOWER) explode_at(o->x, o->y + 8, 1);
        o->type = O_NONE;
        r = new_obj(O_RUIN, x, y);
        if (r) r->t = 0;
        hud_dirty = 2;
        return;
    }
    if (o->type == O_SHIP || o->type == O_CRUISER) {
        /* Schiff sinkt ueber den Bug */
        short cr = (o->type == O_CRUISER), x = o->x, y = o->y - (cr ? 18 : 12);
        obj_t *w;
        o->type = O_NONE;
        w = new_obj(O_WRECK, x, y);
        if (w) {
            w->hp = cr; w->t = 0;
            w->spr = cr ? spr_cruiser_sink[0] : spr_ship_sink[0];
            w->w = (short)w->spr[2]; w->h = (short)w->spr[1];
        }
        hud_dirty = 2;
        return;
    }
    o->type = O_NONE;
    hud_dirty = 2;
}

static short crash_flick;   /* Rahmen flackert nach einem Abschuss */
static void crash(void)
{
    if (pstate == P_CRASH || invul) return;
    crash_flick = 36;
    pstate = P_CRASH; ptimer = 75;
    explode_at(pwx + 8, py - 2, 1);
    sfx_explo(80);
    speed = 0; vel = 0;
}

static short overlap(short ax, short ay, short aw, short ah, short bx, short by, short bw, short bh)
{
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

static void fire_at_player(obj_t *o, short sp)
{
    short dx = (pwx + 16) - (o->x + o->w / 2), dy = (py + 6) - o->y;
    short adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
    short dist = (adx > ady ? adx + ady / 2 : ady + adx / 2) + 1;
    obj_t *s = new_obj(O_SHELL, o->x + o->w / 2 - 1, o->y);
    if (!s) return;
    s->vx = (short)((s32)dx * sp * 16 / dist);
    s->vy = (short)((s32)dy * sp * 16 / dist);
    s->t = 70;
}

/* Hubschrauber fliegen bodennah (ueber der Stadt hoeher), Jets bleiben oben */
#define JET_YMAX 84
static short heli_alt(short wx)
{
    short g = ground_y(wx), g2 = ground_y(wx - 24);
    if (g2 < g) g = g2;
    return (short)(g - 12 - (tmap[wx] == T_CITY ? 56 : 14));
}
static COLD void spawn_air(void)
{
    obj_t *o;
    short y;
    if (rndr(3) == 0 && level >= 2 && tmap[camx + 320] != T_SEA) {
        y = heli_alt(camx + 340);
        o = new_obj(O_HELI, camx + 330, y);
        if (o) { o->vx = -1; o->hp = 2; o->t = rndr(64); }
    } else {
        y = py - 20 + rndr(40);
        if (y < 24) y = 24;
        if (y > JET_YMAX) y = JET_YMAX;
        o = new_obj(O_JET, camx + 330, y);
        if (o) { o->vx = (short)(-3 - (level > 3 ? 2 : level / 2)); o->t = 20 + rndr(40); }
    }
}

/* ---------------- Wetter ---------------- */
static const u16 sky_tab[7][30] = {
    { 0x000, 0x000, 0x013, 0x013, 0x024, 0x124, 0x125, 0x135, 0x136, 0x146, 0x246, 0x247, 0x257, 0x257, 0x357, 0x367, 0x367, 0x467, 0x467, 0x477, 0x477, 0x577, 0x577, 0x577, 0x577, 0x577, 0x577, 0x577, 0x577, 0x577 },
    { 0x000, 0x000, 0x123, 0x123, 0x234, 0x234, 0x234, 0x345, 0x345, 0x345, 0x456, 0x456, 0x456, 0x456, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567, 0x567 },
    { 0x000, 0x000, 0x001, 0x001, 0x112, 0x112, 0x112, 0x223, 0x223, 0x223, 0x223, 0x334, 0x334, 0x334, 0x334, 0x445, 0x445, 0x445, 0x445, 0x445, 0x445, 0x445, 0x445, 0x445, 0x445, 0x445, 0x445, 0x445, 0x445, 0x445 },
    { 0x000, 0x000, 0x000, 0x001, 0x001, 0x001, 0x112, 0x112, 0x112, 0x112, 0x223, 0x223, 0x223, 0x223, 0x223, 0x334, 0x334, 0x334, 0x334, 0x334, 0x334, 0x334, 0x334, 0x334, 0x334, 0x334, 0x334, 0x334, 0x334, 0x334 },
    { 0x000, 0x000, 0x000, 0x000, 0x001, 0x001, 0x001, 0x001, 0x002, 0x002, 0x002, 0x002, 0x003, 0x003, 0x003, 0x113, 0x113, 0x113, 0x113, 0x113, 0x113, 0x113, 0x113, 0x113, 0x113, 0x113, 0x113, 0x113, 0x113, 0x113 },
    { 0x000, 0x000, 0x333, 0x333, 0x333, 0x333, 0x444, 0x444, 0x444, 0x444, 0x444, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555, 0x555 },
    { 0x000, 0x000, 0x000, 0x111, 0x111, 0x111, 0x111, 0x222, 0x222, 0x222, 0x222, 0x222, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333, 0x333 } };
static const u16 *const bolt_spr[4] = { spr_bolt0, spr_bolt1, spr_bolt2, spr_bolt3 };
static short whale_timer;
static short wx_sky, wx_ncloud, wx_dark, wx_bolt_min, wx_bolt_rnd, wx_night, wx_fog, horn_cool;

/* Palette: 0 normal, 1 Nacht (abgedunkelt), 2 Nebel (zum Grau hin), 3 beides.
   Rot und Gelb (Feuer, Fenster, Anzeige) bleiben hell. */
static void set_pal(short m)
{
    short i, ch;
    for (i = 0; i < 16; i++) {
        u16 c = palette[i], o = 0;
        if (m == 0 || i == 0 || i == 11 || i == 12) { HW_PAL[i] = c; continue; }
        for (ch = 0; ch < 3; ch++) {
            short v = (short)((c >> (ch * 4)) & 7);
            if (m & 2) v = (short)((v + 5 + 1) >> 1);   /* Richtung Grau 5 */
            if (m & 1) v = (short)((v * 5 + 4) >> 3);   /* dunkler */
            if (i == 9 && v < 5) v = 5;                  /* Weiss lesbar halten */
            o |= (u16)(v << (ch * 4));
        }
        HW_PAL[i] = o;
    }
}
static short bolt_state, bolt_t, bolt_c, bolt_wx, bolt_seed;
static COLD void depot_blast(short bolt);

static void set_sky(short k)
{
    short i;
    for (i = 0; i < 30; i++) raster_tab[i] = sky_tab[k][i];
}
static void sky_flash(u16 c)
{
    short i;
    for (i = 2; i < 30; i++) raster_tab[i] = c;
}

/* Wetter je Stufe: klar, bewoelkt, dunkel mit Gewitter, Sturm */
static COLD void set_weather(void)
{
    static const u8 seq[8] = {0, 1, 2, 3, 1, 2, 0, 3};
    short k = seq[(level - 1) & 7], f = (level - 1) / 8;
    if (level == 8 || level == 12 || level == 15) k = level == 15 ? 0 : 1;   /* Schlachten: Tag, kein Nebel */
#ifdef TESTWEATHER
    k = TESTWEATHER;
#endif
    wx_sky = k;
    wx_ncloud = k == 0 ? 4 : k == 1 ? 7 : 8;
    wx_dark = k >= 2;
    wx_bolt_min = k == 2 ? 220 - f * 40 : k == 3 ? 110 - f * 20 : 0;
    wx_bolt_rnd = k == 2 ? 250 : 150;
    if (wx_bolt_min && wx_bolt_min < 60) wx_bolt_min = 60;
#ifdef TESTBOLT
    wx_bolt_min = TESTBOLT; wx_bolt_rnd = 10;
#endif
    bolt_state = 0; bolt_t = 150;
    /* ab Stufe 2 per Zufall Nacht und/oder Nebel */
    wx_night = wx_fog = 0;
    if (level >= 2) {
        u16 r = (u16)(rnd() ^ (u16)vbl_count);
        wx_night = (r % 3) == 0;
        wx_fog = ((r >> 4) % 3) == 0;
        if (level == 8 || level == 12 || level == 15) wx_night = wx_fog = 0;
    }
#ifdef TESTNIGHT
    wx_night = TESTNIGHT;
#endif
#ifdef TESTFOG
    wx_fog = TESTFOG;
#endif
    if (wx_night && wx_fog) wx_sky = 6;
    else if (wx_night) wx_sky = 4;
    else if (wx_fog) { wx_sky = 5; if (wx_ncloud > 2) wx_ncloud = 2; }
    set_pal((short)(wx_night ? (wx_fog ? 3 : 1) : (wx_fog ? 2 : 0)));
    set_sky(wx_sky);
    horn_cool = 60; crash_flick = 0;
    whale_timer = (short)(120 + rndr(200));
#ifdef TESTWHALE
    whale_timer = 30;
#endif
}

static void crash(void);
static void explode_at(short x, short y, short big);
static short overlap(short ax, short ay, short aw, short ah, short bx, short by, short bw, short bh);
static COLD void weather_update(void)
{
    if (bolt_state == 0) {
        if (!wx_bolt_min || --bolt_t > 0) return;
        bolt_t = wx_bolt_min + rndr(wx_bolt_rnd);
        if (pstate != P_FLY || camx < 300 || camx > LEVEL_PX - 700) return;
        bolt_wx = pwx + 50 + rndr(190);
        if (bolt_wx > camx + 296) bolt_wx = camx + 296;
        /* der Mast der Tankstelle zieht Blitze an */
        if (depot_ok && depot_x + 21 - camx > 16 && depot_x + 21 - camx < 290 && rndr(2) == 0) bolt_wx = depot_x + 21;
        bolt_seed = (short)rnd(); bolt_state = 1; bolt_c = 0;
        return;
    }
    if (bolt_wx - camx < -16) { bolt_state = 0; set_sky(wx_sky); return; }
    bolt_c++;
    if (bolt_state == 1) {          /* Vorentladung waechst von oben herab */
        if (bolt_c >= 24) {
            short gy = ground_y(bolt_wx + 8);
            bolt_state = 2; bolt_c = 0;
            sky_flash(0x667);
            explode_at(bolt_wx, gy - 12, 0);
            thunder_d = 4 + rndr(12);
            if (depot_ok && bolt_wx + 8 >= depot_x - 2 && bolt_wx + 8 <= depot_x + 38) depot_blast(1);
        }
        return;
    }
    /* Einschlag */
    if (bolt_c == 1) sky_flash(0x445);
    if (bolt_c == 2) set_sky(wx_sky);
    if (bolt_c == 3) sky_flash(0x556);
    if (bolt_c == 4) set_sky(wx_sky);
    if (pstate == P_FLY && !invul) {
        short gy = ground_y(bolt_wx + 8);
        if (overlap(pwx + 3, py + 3, 26, 7, bolt_wx + 4, PF_TOP, 8, (short)(gy - PF_TOP))) crash();
    }
    if (bolt_c >= 6) { bolt_state = 0; set_sky(wx_sky); }
}

static void draw_bolt(u8 *scr)
{
    short sx, gy, n, y0, i, k;
    if (!bolt_state) return;
    sx = bolt_wx - camx;
    gy = ground_y(bolt_wx + 8);
    n = (short)((gy - PF_TOP + 16) >> 4);
    y0 = (short)(gy + 1 - n * 16);
    k = n;
    if (bolt_state == 1) {
        if ((bolt_c % 3) == 2) return;           /* Flackern */
        k = (short)(n * bolt_c / 24);
        if (k < 1) k = 1;
    } else if (bolt_c == 3) return;
    for (i = 0; i < k; i++) draw_spr(scr, bolt_spr[(bolt_seed + i) & 3], sx, (short)(y0 + i * 16));
}

/* Gelaendestreifen im Ring neu berechnen (z. B. nach Brueckentreffer) */
/* Bombe trifft Bruecke: Stueck herausbrechen */
static COLD void destroy_bridge(short bx)
{
    short x, i, x0 = bx, x1 = bx;
    while (x0 > 0 && tmap[x0 - 1] == T_BRIDGE) x0--;
    while (x1 < LEVEL_PX && tmap[x1] == T_BRIDGE) x1++;
    if (x1 <= x0) return;
    /* Fahrzeuge auf der Bruecke stuerzen mit ab */
    for (i = 0; i < MAXOBJ; i++)
        if ((objs[i].type == O_TANK || objs[i].type == O_JEEP) && objs[i].x + objs[i].w > x0 && objs[i].x < x1)
            kill_obj(&objs[i]);
    for (x = x0; x < x1; x++) { tmap[x] = T_SEA; hmap[x] = 3; }
    score += 500;
    hud_dirty = 2;
    for (x = x0 + 16; x < x1 - 8; x += 56) explode_at(x + rndr(12), 199 - 16 - 14, 0);
    sfx_explo(70);
    for (x = x0 + 4; x < x1 - 8; x += 30) {   /* Truemmer fallen in den Fluss */
        obj_t *d = new_obj(O_DEBRIS, x + rndr(8), 199 - 18);
        if (d) { d->vy = -16 - rndr(24); d->vx = rndr(3) - 1; }
    }
    rg_request(x0, x1);
    rg_rate = 9;   /* etwa ein Streifen pro Bild, Explosionen decken den Umbau */
}

/* ---------------- eigener Traeger: Bombenschaden ---------------- */
/* sinkender Traeger als 13 Sprites zu je 16 Pixel, Zeilen oberhalb der Wasserlinie */
#define CAR_G 13
#define CAR_H 32
static u16 car_spr[CAR_G][3 + CAR_H * 5];
static u8 car_tmp[TERR_H * 16];
static u8 car_sh[CAR_G * 16], car_st[CAR_G * 16], car_sc[CAR_G * 16];   /* gesicherter Traeger */
static void car_capture(short x0, short g)
{
    short i, k;
    short j = (short)((x0 >> 4) + g);
    u16 *d = car_spr[g];
    if (g < 0 || g >= CAR_G) return;
    if (j <= ready_upto && j > ready_upto - RING + 1) {
        /* schnell: fertige Bitplanes aus dem Gelaendering (Fassung ohne Verschiebung) */
        short slot = (short)(j % RING);
        d[0] = 1; d[1] = CAR_H; d[2] = 16;
        d += 3;
        for (k = 0; k < CAR_H; k++) {
            const u16 *v = &vbuf[0][TERR_H - 1 - (SEA_H + CAR_H - k)][slot * 4];
            d[1] = v[0]; d[2] = v[1]; d[3] = v[2]; d[4] = v[3];
            d[0] = (u16)(v[0] | v[1] | v[2] | v[3]);
            d += 5;
        }
        return;
    }
    /* sonst (ausserhalb des Rings) aus den gesicherten Daten berechnen */
    for (i = 0; i < 16; i++) {   /* Spalte kurz zuruecksetzen, abbilden, wieder Meer */
        short x = (short)(x0 + g * 16 + i), q = (short)(g * 16 + i);
        u8 h = hmap[x], t = tmap[x], c = hcut[x];
        hmap[x] = car_sh[q]; tmap[x] = car_st[q]; hcut[x] = car_sc[q];
        fill_column(x, car_tmp + i);
        hmap[x] = h; tmap[x] = t; hcut[x] = c;
    }
    d[0] = 1; d[1] = CAR_H; d[2] = 16;
    d += 3;
    for (k = 0; k < CAR_H; k++) {
        short a = SEA_H + CAR_H - k, r = TERR_H - 1 - a;
        u16 m = 0, p0 = 0, p1 = 0, p2 = 0, p3 = 0;
        for (i = 0; i < 16; i++) {
            u8 c = (u8)(car_tmp[r * 16 + i] >> 2);
            u16 bit = (u16)(0x8000 >> i);
            if (!c) continue;
            m |= bit;
            if (c & 1) p0 |= bit;
            if (c & 2) p1 |= bit;
            if (c & 4) p2 |= bit;
            if (c & 8) p3 |= bit;
        }
        d[0] = m; d[1] = p0; d[2] = p1; d[3] = p2; d[4] = p3;
        d += 5;
    }
}
static void draw_carrier_sink(u8 *scr)
{
    short g, x0, tilt, drop;
    if (car_ph < 1) return;
    x0 = car_sink == 2 ? goal_x0 : deck_x0;
    tilt = car_ph == 3 ? (car_k < 18 ? (short)(car_k * 4 / 3) : 24) : 0;
    drop = car_ph == 3 ? (short)(car_k * car_k / 27) : 0;
    spr_ymax = 199 - SEA_H;
    for (g = 0; g < car_ng; g++)   /* Bug (rechts) taucht zuerst ab, Heck hebt sich */
        draw_spr(scr, car_spr[g], (short)(x0 + g * 16 - camx), (short)(199 - SEA_H - CAR_H + drop + tilt * (g - 4) / 10));
    spr_ymax = 200;
}

static COLD void carrier_hit(short bx)
{
    short c = bx < LEVEL_PX / 2 ? 0 : 1, x0 = c ? goal_x0 : deck_x0, x, i;
    if (car_sink) return;
    if (car_hits[c] < 4) car_smk[c][car_hits[c]] = bx;
    car_hits[c]++;
    for (x = bx - 7; x < bx + 7; x++) if (x >= x0 && x < x0 + 200 && tmap[x] == T_DECK) hcut[x] |= 0x80;
    explode_at(bx - 8, ground_y(bx) - 22, 1);
    rg_request(bx - 8, bx + 8);
    if (car_hits[c] >= 4) {
        car_sink = (short)(c + 1); car_sink_t = 0; car_ph = 1;
        for (i = 0; i < MAXOBJ; i++)
            if ((objs[i].type == O_PARKED || objs[i].type == O_MAST) && objs[i].x >= x0 - 16 && objs[i].x < x0 + 200) {
                explode_at(objs[i].x + 8, objs[i].y - 4, 0);
                objs[i].type = O_NONE;
            }
        show_msg("TR\x8eGER SINKT!", 250);
    } else show_msg("EIGENER TR\x8eGER GETROFFEN!", 90);
}

static void carrier_update(void)
{
    short c, i;
    for (c = 0; c < 2; c++)
        for (i = 0; i < car_hits[c] && i < 4; i++) {
            short sx = car_smk[c][i] - camx;
            if (!car_sink && ((frame + i * 3) & 7) == 0 && sx > -8 && sx < 320) {
                obj_t *sm = new_obj(O_SMOKE, car_smk[c][i] - 4 + rndr(6), ground_y(car_smk[c][i]) - 10);
                if (sm) sm->t = 18;
            }
        }
    if (car_sink) {
        short x0 = car_sink == 2 ? goal_x0 : deck_x0;
        car_sink_t++;
        if (car_ph == 1) {
            /* Traeger sichern, Gelaende sofort zu Meer; Neuaufbau laeuft von links nach rechts,
               die Sprites (aus dem Gelaendering kopiert) decken den Traeger dabei ab */
            if (car_sink_t == 1) {
                for (i = 0; i < CAR_G * 16; i++) {
                    car_sh[i] = hmap[x0 + i]; car_st[i] = tmap[x0 + i]; car_sc[i] = hcut[x0 + i];
                }
                for (car_ng = 0; car_ng < CAR_G; car_ng++) PF(0, car_capture(x0, car_ng));
                for (i = 0; i < CAR_G * 16; i++) { tmap[x0 + i] = T_SEA; hmap[x0 + i] = 3; hcut[x0 + i] = 0; }
                rg_request(x0, x0 + CAR_G * 16 - 1);
                rg_rate = 12;
            }
            if ((car_sink_t & 3) == 0) explode_at(x0 + 10 + rndr(180), 199 - SEA_H - 22, 0);
            if (car_ng >= CAR_G) { car_ph = 2; car_k = 0; }
        } else if (car_ph == 2) {
            if (!rg_active) { car_ph = 3; rg_rate = 0; }
        } else if (car_ph == 3) {
            car_k++;
            if ((car_k & 7) == 0 && car_k < 28) explode_at(x0 + 20 + rndr(160), 199 - SEA_H - 20 + car_k / 2, 0);
            if (car_k >= 36) {
                car_ph = 0; car_sink = 0;
                car_hits[0] = car_hits[1] = 0;
                pstate = P_OVER; ptimer = 110;
                show_msg("TR\x8eGER VERLOREN - SPIEL VORBEI", 110);
            }
        }
    }
}

/* Palast und Burg: aus Teilen zusammengesetzt; Treffer 1-4 brechen Teile ab, der 5. bringt alles zum Einsturz */
static void dspr(u8 *scr, const u16 *spr, short x, short bottom) { draw_spr(scr, spr, x, (short)(bottom - (short)spr[1])); }
static void draw_landmark(u8 *scr, obj_t *o)
{
    short x = o->x - camx, b = o->y + o->h, d = 5 - o->hp;
    if (o->type == O_PALACE) {
        dspr(scr, d >= 2 ? spr_pal_palas_b : spr_pal_palas, x + 6, b);
        dspr(scr, d >= 1 ? spr_pal_tall_b : spr_pal_tall, x, b);
        dspr(scr, spr_pal_turret, x + 44, b);
        dspr(scr, d >= 3 ? spr_pal_square_b : spr_pal_square, x + 50, b);
        dspr(scr, d >= 4 ? spr_pal_wing_b : spr_pal_wing, x + 62, b);
        dspr(scr, d >= 4 ? spr_pal_turret_b : spr_pal_turret, x + 88, b);
        if (d >= 1) dspr(scr, spr_hole, x + 1, b - 10);
        if (d >= 2) dspr(scr, spr_hole, x + 30, b - 16);
        if (d >= 3) dspr(scr, spr_hole, x + 53, b - 8);
        if (d >= 4) { dspr(scr, spr_hole, x + 72, b - 6); dspr(scr, spr_hole, x + 20, b - 4); }
    } else {
        dspr(scr, d >= 2 ? spr_cas_tower_b : spr_cas_tower, x, b);
        dspr(scr, d >= 1 ? spr_cas_wall_b : spr_cas_wall, x + 14, b);
        dspr(scr, d >= 3 ? spr_cas_keep_b : spr_cas_keep, x + 44, b);
        dspr(scr, d >= 4 ? spr_cas_wall_b : spr_cas_wall, x + 68, b);
        dspr(scr, d >= 4 ? spr_cas_tower_b : spr_cas_tower, x + 98, b);
        if (d >= 1) dspr(scr, spr_hole, x + 20, b - 4);
        if (d >= 2) dspr(scr, spr_hole, x + 4, b - 10);
        if (d >= 3) dspr(scr, spr_hole, x + 52, b - 8);
        if (d >= 4) dspr(scr, spr_hole, x + 74, b - 6);
    }
}
static COLD void landmark_hit(obj_t *o, short bx)
{
    short b = o->y + o->h, i;
    if (--o->hp > 0) {
        explode_at(bx - 8, (short)(b - 26 - rndr(12)), 1);
        score += 200; hud_dirty = 2;
        return;
    }
    for (i = 0; i < 5; i++) explode_at((short)(o->x + 4 + i * (o->w - 16) / 4), (short)(b - 18 - (i & 1) * 14), 1);
    for (i = 0; i < 6; i++) {
        obj_t *d = new_obj(O_DEBRIS, o->x + rndr(o->w), b - 20);
        if (d) { d->vx = rndr(5) - 2; d->vy = -40 - rndr(30); d->fy = 0; }
    }
    for (i = 0; i < 4; i++) { obj_t *r = new_obj(O_RUIN, (short)(o->x + i * (o->w - 24) / 3), (short)(b - 4)); if (r) r->t = 0; }
    show_msg(o->type == O_PALACE ? "SCHLOSS ZERST\x99RT!" : "BURG ZERST\x99RT!", 100);
    score += 2000; hud_dirty = 2;
    sfx_explo(90);
    o->type = O_NONE;
}

/* Fontaene, wenn eine Bombe ins Wasser faellt */
static void water_splash(short x)
{
    obj_t *sp = new_obj(O_SPLASH, x, 199 - SEA_H - 22);
    if (sp) { sp->fy = 0; sp->t = 0; }
    sfx_splash();
}
/* Leuchtreklamen der Kneipen: CLUB, DISCO, BORDELL (an / flackernd aus) */
static const u16 *const pub_on[4] = { spr_pub0_on, spr_pub1_on, spr_pub2_on, spr_pub3_on };
static const u16 *const pub_off[4] = { spr_pub0_off, spr_pub1_off, spr_pub2_off, spr_pub3_off };
static short PUB_SIGN(short x)
{
    short i;
    for (i = 0; i < n_pub; i++) if (pub_x[i] == x) return (short)(i & 3);
    return 0;
}
static const u16 *civ_spr(short kind, short ph)
{
    switch (kind) {
    case 1: return ph ? spr_lady1 : spr_lady0;
    case 3: return ph ? spr_cat1 : spr_cat0;
    default: return ph ? spr_sailor1 : spr_sailor0;
    }
}
/* Fehlwurf: Bombenkrater im Boden (Mulde, dunkel verbrannter Rand) */
static COLD void make_crater(short bx)
{
    short x;
    for (x = bx - 8; x <= bx + 8; x++) {
        short t = tmap[x], dx = x < bx ? bx - x : x - bx, dep = (8 - dx) >> 1;
        if (t == T_SEA || t == T_DECK || t == T_ISLAND || t == T_BRIDGE || t == T_PAD) continue;
        if (dx <= 7) {
            if (!(hcut[x] & 0x40) && dep > 0 && hmap[x] > dep + 4) hmap[x] = (u8)(hmap[x] - dep);
            hcut[x] |= 0x40;
        }
    }
    rg_request(bx - 8, bx + 9);
}
/* Passant getroffen: 300 Punkte Abzug */
static void civ_hit(obj_t *e)
{
    obj_t *st = new_obj(O_STAR, e->x, e->y + 2);
    if (st) st->t = 8;
    e->type = O_NONE;
    if (e->fy == 3) { score = score > 500 ? score - 500 : 0; show_msg("DIE ROSAROTE KATZE! -500", 100); }
    else { score = score > 300 ? score - 300 : 0; show_msg("ZIVILIST GETROFFEN! -300", 100); }
    hud_dirty = 2;
}
/* Wal getroffen: taucht ab, 300 Punkte Abzug */
static void whale_hit(obj_t *w)
{
    water_splash(w->x + 12);
    w->type = O_NONE;
    score = score > 300 ? score - 300 : 0; hud_dirty = 2;
    show_msg("DEN WAL GETROFFEN! -300", 100);
}
/* gelegentlich ein Wal bei gutem Wetter */
static void whale_maybe(void)
{
    short i, wx;
    if (level < 2 || wx_sky > 1 || wx_night || wx_fog || pstate != P_FLY) return;
    if (--whale_timer > 0) return;
    whale_timer = (short)(350 + rndr(400));
    for (i = 0; i < MAXOBJ; i++) if (objs[i].type == O_WHALE) return;
    wx = (short)(camx + 180 + rndr(100));
    if (wx + 48 >= LEVEL_PX) return;
    for (i = -8; i < 48; i += 4) if (tmap[wx + i] != T_SEA) { whale_timer = 40; return; }
    for (i = 0; i < MAXOBJ; i++)
        if ((objs[i].type == O_SHIP || objs[i].type == O_CRUISER) && objs[i].x > wx - 60 && objs[i].x < wx + 80) { whale_timer = 40; return; }
    {
        obj_t *o = new_obj(O_WHALE, wx, 199 - SEA_H + 2);
        if (o) { o->t = 0; smp_play(whale_smp, WHALE_LEN, WHALE_TDDR); }
    }
}

/* eigener Traeger: Flak schiesst Lenkraketen ab, die in seine Naehe kommen */
static short cflak_cool;
/* Pilot landet im Wasser: Schlauchboot blaest sich auf */
static void to_raft(obj_t *o)
{
    o->x -= 6; o->fx = 2; o->t = 0; o->spr = spr_raft0; o->w = 12; o->h = 6;
    o->y = (short)(ground_y(o->x + 6) - 3);
    sfx_splash();
}

static short flak_aimed(short i)
{
    short k;
    for (k = 0; k < MAXOBJ; k++) if (objs[k].type == O_FSHOT && objs[k].hp == i) return 1;
    return 0;
}

static void carrier_flak(void)
{
    short c, i;
    if (cflak_cool > 0) { cflak_cool--; return; }
    for (c = 0; c < 2; c++) {
        short x0 = c ? goal_x0 : deck_x0, gx = x0 + 19, gy;
        if (car_sink == c + 1 || gx - camx < -40 || gx - camx > 360) continue;
        gy = ground_y(gx) - 5;
        for (i = 0; i < MAXOBJ; i++) {
            obj_t *m = &objs[i];
            if (m->type == O_GMISSILE && !flak_aimed(i) && m->x > x0 - 160 && m->x < x0 + 300 && m->x - camx > -4 && m->x - camx < 318) {
                /* auf den Punkt zielen, an dem die Rakete in ein paar Bildern sein wird */
                short tx = m->x + 4 + (m->vx >> 2), ty = m->y + 1 + (m->vy >> 2);
                short dx = tx - gx, dy = ty - gy;
                short adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
                short dist = (adx > ady ? adx + ady / 2 : ady + adx / 2) + 1;
                obj_t *f = new_obj(O_FSHOT, gx, gy);
                if (f) {   /* das Geschoss folgt seiner Rakete und trifft sicher */
                    f->vx = (short)((s32)dx * 160 / dist); f->vy = (short)((s32)dy * 160 / dist);
                    f->t = 60; f->hp = i;
                    sfx_b(1, 6, 0x30);
                }
                cflak_cool = 6;
                return;
            }
        }
    }
}

/* Hochhaus: zwei Treffer beschaedigen sichtbar, der dritte sprengt es */
static void tower_hit(obj_t *o)
{
    short v = (o->spr == spr_tower1 || o->spr == spr_tower1_d1 || o->spr == spr_tower1_d2);
    if (--o->hp <= 0) { kill_obj(o); return; }
    if (o->hp == 2) {
        o->spr = v ? spr_tower1_d1 : spr_tower0_d1;
        explode_at(o->x + o->w - 12, o->y - 4, 0);
    } else {
        o->spr = v ? spr_tower1_d2 : spr_tower0_d2;
        explode_at(o->x + o->w / 2 - 8, o->y + o->h / 3 - 10, 1);
    }
    score += 50; hud_dirty = 2;
}
/* eigene Tankstelle zerbombt: heftige Explosion, linker Teil der Landebahn wird zum Krater */
static COLD void depot_blast(short bolt)
{
    short i, x;
    depot_ok = 0;
    for (i = 0; i < MAXOBJ; i++) if (objs[i].type == O_DEPOT) objs[i].type = O_NONE;
    for (i = 0; i < 5; i++) explode_at(depot_x - 6 + i * 12, ground_y(depot_x + 16) - 18 - (i & 1) * 10, 1);
    explode_at(pad_x0 + 4, ground_y(pad_x0) - 14, 1);
    explode_at(pad_x0 + 26, ground_y(pad_x0) - 10, 1);
    for (i = 0; i < 6; i++) {
        obj_t *d = new_obj(O_DEBRIS, depot_x + rndr(36), ground_y(depot_x) - 8);
        if (d) { d->vx = rndr(5) - 2; d->vy = -36 - rndr(30); d->fy = 0; }
    }
    for (x = pad_x0; x < pad_x0 + 52; x++) hcut[x] |= 0x80;
    rg_request(pad_x0, pad_x0 + 52);
    sfx_explo(70);
    if (bolt) { show_msg("BLITZ TRIFFT TANKSTELLE!", 110); return; }
    score = score > 500 ? score - 500 : 0; hud_dirty = 2;
    show_msg("TANKSTELLE ZERST\x99RT! -500", 110);
}

/* ---------------- Seeschlacht und feindlicher Traeger ---------------- */
static short ecar_box(obj_t *e, short x, short y, short w, short h)
{   /* Rumpf mit Deck, dazu die Insel */
    return overlap(x, y, w, h, e->x + 2, e->y + 12, e->w - 4, e->h - 12) || overlap(x, y, w, h, e->x + 22, e->y, 16, 12);
}
static COLD void ecar_hit(obj_t *e, short dmg, short x)
{
    if (e->fy) return;
    e->hp -= dmg;
    explode_at(x - 8, e->y + 4, dmg > 1);
    if (e->hp <= 0) {
        e->fy = 1; ecar_alive = 0;
        score += 5000; hud_dirty = 2;
        show_msg("FEINDLICHER TR\x8eGER VERSENKT! +5000", 140);
        sfx_explo(90);
    } else if (dmg > 1) show_msg("FEINDLICHER TR\x8eGER GETROFFEN!", 50);
}
static void fire_at(obj_t *o, short sx0, short sy0, short tx, short ty, short sp, short mark)
{
    short dx = tx - sx0, dy = ty - sy0;
    short adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
    short dist = (adx > ady ? adx + ady / 2 : ady + adx / 2) + 1;
    obj_t *s = new_obj(O_SHELL, sx0, sy0);
    (void)o;
    if (!s) return;
    s->vx = (short)((s32)dx * sp * 16 / dist);
    s->vy = (short)((s32)dy * sp * 16 / dist);
    s->t = mark == 2 ? (short)(dist / sp + 1) : 70;
    s->hp = mark;
}
/* Granate eines feindlichen Schiffs trifft den eigenen Traeger: erst jeder dritte Treffer
   zaehlt als schwerer Treffer (vier davon versenken ihn) */
static COLD void car_shell_hit(short bx)
{
    car_ehit++;
    if (car_ehit % 3 == 0) carrier_hit(bx);
    else {
        explode_at(bx - 8, ground_y(bx) - 14, 0);
        if (!msg_timer) show_msg("EIGENER TR\x8eGER UNTER BESCHUSS!", 50);
    }
}
static void ally_down(obj_t *a)
{
    explode_at(a->x + 8, a->y - 4, 1);
    a->type = O_NONE;
    show_msg("BEFREUNDETER HARRIER ABGESCHOSSEN!", 90);
}

COLD static void update_objects(void)
{
    short i;
    /* neue Bodenobjekte aktivieren */
    while (next_spawn < nspawn && spawns[next_spawn].x < camx + 336) {
        spawn_t *sp = &spawns[next_spawn++];
        obj_t *o;
        if (sp->x + 120 < camx) { if (sp->type == O_ECAR) ecar_alive = 0; continue; }   /* laengst vorbei (Neustart weiter rechts) */
        o = new_obj(sp->type, sp->x, 0);
        if (!o && sp->type == O_ECAR) { next_spawn--; break; }   /* Traeger muss erscheinen: spaeter nochmal */
        if (o) {
            short gy;
            if (o->type == O_PALACE) { o->w = 100; o->h = 48; }
            if (o->type == O_CASTLE) { o->w = 112; o->h = 44; }
            if (o->type == O_HOUSE || o->type == O_TOWER) {   /* Variante nach Lage */
                if ((sp->x >> 3) & 1) o->spr = o->type == O_HOUSE ? spr_house1 : spr_tower1;
                if (o->type == O_HOUSE && harbour && sp->x > 4290) {   /* Hafen: Kneipe, Lagerhaus, Kran */
                    o->fx = sp->x >= 4550 ? 3 : ((sp->x >> 4) % 3 == 0) ? 2 : 1;
                    o->spr = o->fx == 3 ? spr_crane : o->fx == 2 ? spr_warehouse : pub_on[PUB_SIGN(sp->x)];
                }
                o->w = (short)o->spr[2]; o->h = (short)o->spr[1];
            }
            gy = ground_y(sp->x + o->w / 2);
            short gl = ground_y(sp->x + 2), gr = ground_y(sp->x + o->w - 2);
            if (gl > gy) gy = gl;
            if (gr > gy) gy = gr;
            o->y = (short)(gy - o->h + 1);
            if (o->type == O_SHIP) { o->y += 3; o->vx = -1; o->hp = 3; }
            if (o->type == O_CRUISER) { o->y += 5; o->hp = 6; }
            if (o->type == O_ECAR) {
                o->hp = level == 15 ? 16 : 12; o->vx = 0; o->fy = 0;
                show_msg("FEINDLICHER TR\x8eGER VORAUS!", 90);
                {   /* zwei befreundete Harrier starten vom eigenen Traeger */
                    obj_t *a = new_obj(O_ALLY, goal_x0 + 40, 60);
                    if (a) { a->hp = 0; a->t = 0; }
                    a = new_obj(O_ALLY, goal_x0 + 110, 96);
                    if (a) { a->hp = 1; a->t = 40; }
                }
            }
            if (o->type == O_SUB) { o->hp = 2; o->t = 40 + rndr(16); o->vy = o->h + 2; }
            if (o->type == O_TANK || o->type == O_JEEP) { o->vx = (rnd() & 1) ? 1 : -1; o->fx = 40 + rndr(120); o->fy = 0; }
            if (o->type == O_TANK) o->hp = 2;
            if (o->type == O_BUNKER) o->hp = 2;
            if (o->type == O_HOUSE) o->hp = o->fx == 3 ? 2 : 3;
            if (o->type == O_CIVIL) { o->fy = sp->x & 3; o->vx = o->fy == 1 ? 0 : (rnd() & 1) ? 1 : -1; o->spr = civ_spr(o->fy, 0); o->w = (short)o->spr[2]; o->h = (short)o->spr[1]; o->y = (short)(ground_y(o->x + 2) - o->h + 1); }
            if (o->type == O_TOWER) o->hp = 3;
            if (o->type == O_PALACE || o->type == O_CASTLE) o->hp = 5;
            if (o->type == O_DEPOT && !depot_ok) o->type = O_NONE;
            o->t = rndr(80);
            if (o->type == O_CRUISER) o->t = 1;   /* feuert sofort beim Erscheinen */
            if (o->type == O_ECAR) o->t = 40;
        }
    }
    for (i = 0; i < MAXOBJ; i++) {
        obj_t *o = &objs[i];
        short sx;
        if (o->type == O_NONE) continue;
        sx = o->x - camx;
        if ((sx + o->w < -48 || sx > 400) && o->type != O_ECAR && o->type != O_ALLY) { o->type = O_NONE; continue; }
        switch (o->type) {
        case O_JEEP:
        case O_TANK:
            /* faehrt eine Weile, haelt kurz an, wendet manchmal; Jeeps schneller und ohne Pause */
            if (o->fy > 0) {
                if (--o->fy == 0) { o->fx = 50 + rndr(150); if (rndr(3) == 0) o->vx = -o->vx; }
            } else if (o->type == O_JEEP || (frame & 1)) {
                short nx = o->x + o->vx, w1 = o->w - 1;
                short gy = ground_y(nx + o->w / 2), yy = gy - o->h + 1;
                if (nx < 2 || tmap[nx + 1] == T_SEA || tmap[nx + w1] == T_SEA || tmap[nx + o->w / 2] == T_PAD
                    || tmap[nx + 1] == T_DECK || yy - o->y > 3 || o->y - yy > 3) o->vx = -o->vx;
                else { o->x = nx; o->y = yy; }
                if ((o->x & 1) == 0) o->vy ^= 1;   /* Ketten-/Radphase */
                if (--o->fx <= 0) {
                    if (o->type == O_JEEP) { o->fx = 60 + rndr(160); if (rndr(2) == 0) o->vx = -o->vx; }
                    else o->fy = 12 + rndr(40);
                }
            }
            if (o->type == O_JEEP) {
                o->spr = (o->vx > 0) ? (o->vy ? spr_jeep1_r : spr_jeep_r) : (o->vy ? spr_jeep1 : spr_jeep);
                break;
            }
            o->spr = (o->vx > 0) ? (o->vy ? spr_tank1_r : spr_tank_r) : (o->vy ? spr_tank1 : spr_tank);
            if (--o->t <= 0) {
                o->t = 90 - level * 8 + rndr(60);
                if (sx > 40 && sx < 300 && pstate == P_FLY && py < o->y - 20) fire_at_player(o, 3);
            }
            break;
        case O_FLAK:
        case O_SHIP:
            if (o->type == O_SHIP && wx_fog && horn_cool == 0 && sx > 0 && sx < 300) { horn_play(); horn_cool = 200 + rndr(120); }
            if (o->type == O_SHIP && (frame & 7) == 0) o->x += o->vx;
            if (o->type == O_SHIP && battle && !car_sink && ((frame + i) & 15) == 0 && goal_x0 - o->x > 0 && goal_x0 - camx < 360
                && sx > -30 && sx < 330 && rndr(level == 15 ? 11 : 16) == 0)
                fire_at(o, o->x + o->w / 2, o->y, goal_x0 - 30 + rndr(220), 199 - SEA_H - 6, 4, 2);
            if (--o->t <= 0) {
                o->t = (o->type == O_FLAK ? 55 : 70) - level * 6 + rndr(40);
                if (o->t < 20) o->t = 20;
                if (sx > 30 && sx < 310 && pstate == P_FLY) {
                    if (o->type == O_SHIP && rndr(2) == 0) {   /* Patrouillenboot: Lenkrakete */
                        obj_t *m = new_obj(O_GMISSILE, o->x + 10, o->y - 2);
                        if (m) { m->vx = -30; m->vy = -24; m->t = 150; sfx_b(6, 30, 0x300); }
                    } else fire_at_player(o, 4);
                }
            }
            break;
        case O_LAUNCHER:
            if (--o->t <= 0) {
                o->t = 110 - level * 10 + rndr(90);
                if (o->t < 40) o->t = 40;
                if (sx > px + 30 && sx < 310 && pstate == P_FLY) {
                    obj_t *m = new_obj(O_AMINE, o->x + 4, o->y - 4);
                    if (m) {
                        /* Abschuss nach oben (1/16 Pixel), Scheitel etwa auf Hoehe des Spielers */
                        short h = (o->y - 4) - (py + rndr(48) - 24), v = 24;
                        if (h < 20) h = 20;
                        while (v < 150 && (s32)v * v < 96L * h) v += 4;
                        m->vy = (short)-v;
                        m->t = 0; m->hp = 1;
                        sfx_knack();
                    }
                }
            }
            break;
        case O_AMINE:
            /* steigt, bremst ab, schwebt eine Weile blinkend und zerplatzt dann */
            if (o->vy < 0) {
                o->fy += o->vy;
                o->y += o->fy >> 4; o->fy &= 15;
                o->vy += 3;
                if (o->y < PF_TOP + 4) { o->y = PF_TOP + 4; o->vy = 0; }
            } else {
                o->t++;
                if ((o->t & 31) < 16) { if ((o->t & 3) == 0) o->y++; } else if ((o->t & 3) == 0) o->y--;
                o->spr = (o->t & 8) ? spr_amine1 : spr_amine0;
                if (o->t > 160) { explode_at(o->x - 4, o->y - 4, 0); o->type = O_NONE; }
            }
            break;
        case O_JET:
            o->x += o->vx;
            if (o->y > JET_YMAX) o->y--;   /* vom Traegerdeck gestartet: steigen */
            if (o->t > 0) o->t--;
            if (o->t == 0 && sx > px + 50 && sx < 300 && pstate == P_FLY) {   /* Rakete auf den Harrier, bis zu zwei je Jet */
                obj_t *m = new_obj(O_MISSILE, o->x - 4, o->y + 4);
                if (m) {
                    short dx = sx - px, dy = (py + 6) - (o->y + 4);
                    m->vx = (short)(o->vx - 5);
                    m->vy = (short)((s32)dy * 16 * (-m->vx) / dx);
                    if (m->vy > 40) m->vy = 40; else if (m->vy < -40) m->vy = -40;
                    sfx_b(6, 20, 0x200);
                }
                o->fy++;
                o->t = o->fy < 2 ? 45 : 999;
            }
            /* leicht zur Spielerhoehe steuern */
            if ((frame & 3) == 0 && sx > px + 60) {
                if (o->y + 4 < py + 6 && o->y < JET_YMAX) o->y++; else if (o->y + 4 > py + 6) o->y--;
            }
            break;
        case O_HELI:
            o->x += (frame & 1) ? o->vx : 0;
            o->t++;
            {   /* dem Gelaende folgen, leicht schaukeln */
                short ty = heli_alt(o->x + 10) + (((o->t >> 4) & 1) ? 2 : 0);
                if (o->y < ty) o->y++; else if (o->y > ty) o->y--;
            }
            if ((o->t & 63) == 0 && sx > px + 30 && pstate == P_FLY) {
                obj_t *m = new_obj(O_MISSILE, o->x - 4, o->y + 4);
                if (m) m->vx = -5;
            }
            break;
        case O_CRUISER:
            if (wx_fog && horn_cool == 0 && sx > 0 && sx < 300) { horn_play(); horn_cool = 200 + rndr(120); }
            if (battle && !car_sink && ((frame + i) & 15) == 0 && goal_x0 - o->x > 0 && goal_x0 - camx < 360
                && sx > -30 && sx < 330 && rndr(level == 15 ? 9 : 14) == 0)
                fire_at(o, o->x + 30, o->y, goal_x0 - 30 + rndr(220), 199 - SEA_H - 6, 4, 2);
            if (o->hp <= 3) {   /* beschaedigt: Brandspuren und Rauch */
                o->spr = spr_cruiser_d;
                if ((frame & 7) == 0) { obj_t *sm = new_obj(O_SMOKE, o->x + 18 + rndr(16), o->y + 2); if (sm) sm->t = 16; }
            }
            if (--o->t <= 0) {
                o->t = 75 - level * 8 + rndr(45);
                if (o->t < 35) o->t = 35;
                if (sx > -20 && sx < 318 && pstate == P_FLY) {
                    obj_t *m = new_obj(O_GMISSILE, o->x + 20, o->y - 2);
                    /* Start schraeg nach links oben, dann auf den Harrier zu */
                    if (m) { m->vx = -36; m->vy = -22; m->t = 190; sfx_b(6, 30, 0x300); }
                }
            }
            break;
        case O_GMISSILE: {
            if (o->t > 200) {   /* U-Boot-Rakete: erst senkrecht hoch, dann geradeaus auf den Harrier (ausweichbar) */
                if (o->t == 268) {
                    short dx = (pwx + 16) - (o->x + 1), dy = (py + 6) - (o->y + 4);
                    short adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
                    short dist = (adx > ady ? adx + ady / 2 : ady + adx / 2) + 1;
                    o->vx = (short)((s32)dx * 60 / dist); o->vy = (short)((s32)dy * 60 / dist);
                    o->spr = o->vx < 0 ? spr_gmis_l : spr_gmis_r; o->w = 10; o->h = 3;
                }
                o->fx += o->vx; o->fy += o->vy;
                o->x += o->fx >> 4; o->fx &= 15;
                o->y += o->fy >> 4; o->fy &= 15;
                if ((frame & 3) == 0) { obj_t *sm = new_obj(O_SMOKE, o->t > 268 ? o->x : (o->vx < 0 ? o->x + 9 : o->x - 3), o->t > 268 ? o->y + 9 : o->y); if (sm) sm->t = 12; }
                {   /* trifft auch Feinde */
                    short k;
                    for (k = 0; k < MAXOBJ; k++) {
                        obj_t *e = &objs[k];
                        if ((e->type == O_JET || e->type == O_HELI) && overlap(o->x, o->y, o->w, o->h, e->x, e->y, e->w, e->h)) {
                            kill_obj(e); o->type = O_NONE; sfx_explo(30);
                            show_msg("EIGENTOR! RAKETE TRIFFT FEIND", 60);
                            break;
                        }
                    }
                    if (o->type == O_NONE) break;
                }
                if (--o->t <= 200 || (o->t < 268 && o->y + 3 >= ground_y(o->x + 5)) || o->y < PF_TOP - 8 || o->x < camx - 20 || o->x > camx + 340) {
                    explode_at(o->x - 4, o->y - 7, 0);
                    o->type = O_NONE;
                }
                break;
            }
            /* traege Lenkrakete: lenkt mit begrenzter Beschleunigung und etwas Zittern */
            short dx = (pwx + 16) - (o->x + 5), dy = (py + 6) - (o->y + 1);
            short adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
            short dist = (adx > ady ? adx + ady / 2 : ady + adx / 2) + 1;
            short wvx = (short)((s32)dx * 50 / dist), wvy = (short)((s32)dy * 50 / dist);
            short ax = wvx - o->vx, ay = wvy - o->vy;
            if (pstate != P_FLY) { wvx = o->vx; ax = 0; ay = 2; }
            if (ax > 3) ax = 3; else if (ax < -3) ax = -3;
            if (ay > 3) ay = 3; else if (ay < -3) ay = -3;
            o->vx += ax + rndr(3) - 1;
            o->vy += ay + rndr(3) - 1;
            o->fx += o->vx; o->fy += o->vy;
            o->x += o->fx >> 4; o->fx &= 15;
            o->y += o->fy >> 4; o->fy &= 15;
            o->spr = o->vx < 0 ? spr_gmis_l : spr_gmis_r;
            if ((frame & 3) == 0) { obj_t *sm = new_obj(O_SMOKE, o->vx < 0 ? o->x + 9 : o->x - 3, o->y); if (sm) sm->t = 12; }
            {   /* trifft auch eigene Flugzeuge */
                short k;
                for (k = 0; k < MAXOBJ; k++) {
                    obj_t *e = &objs[k];
                    if ((e->type == O_JET || e->type == O_HELI) && overlap(o->x, o->y, 10, 3, e->x, e->y, e->w, e->h)) {
                        kill_obj(e); o->type = O_NONE; sfx_explo(30);
                        show_msg("EIGENTOR! RAKETE TRIFFT FEIND", 60);
                        break;
                    }
                }
                if (o->type == O_NONE) break;
            }
            if (--o->t <= 0 || o->y + 3 >= ground_y(o->x + 5) || o->y < PF_TOP - 8) {
                explode_at(o->x - 4, o->y - 7, 0);
                o->type = O_NONE;
            }
            break;
        }
        case O_SMOKE:
            if (--o->t <= 0) o->type = O_NONE;
            break;
        case O_SUB: {   /* Zyklus 320 Bilder: getaucht, auftauchen, oben (2 Raketen), abtauchen */
            short ph = (short)(o->t % 320), deep = o->h + 2;
            o->t++;
            if ((frame & 7) == 0) o->x--;
            if (ph < 60) o->vy = deep;
            else if (ph < 80) o->vy = (short)(deep - (ph - 60) * (deep - 3) / 20);
            else if (ph < 220) {
                o->vy = 3;
                if ((ph == 88 || ph == 140) && sx > 8 && sx < 310 && pstate == P_FLY) {
                    obj_t *m = new_obj(O_GMISSILE, o->x + 13, o->y + 3 - 9);
                    if (m) { m->vx = 0; m->vy = -56; m->t = 300; m->spr = spr_gmis_u; m->w = 3; m->h = 9; sfx_b(6, 30, 0x300); }
                }
            } else if (ph < 240) o->vy = (short)(3 + (ph - 220) * (deep - 3) / 20);
            else o->vy = deep;
            if (ph == 60 || ph == 220) {   /* Blubbern und Sonar-Ping beim Auf- und Abtauchen */
                sfx_b(7, 24, 0x300);
                if (sx > -20 && sx < 360) smp_play(sonar_smp, SONAR_LEN, SONAR_TDDR);
            }
            if (ph == 60 && !sub_seen && sx > 0 && sx < 300) { sub_seen = 1; show_msg("ACHTUNG: U-BOOT TAUCHT AUF!", 70); }
            break;
        }
        case O_FSHOT: {   /* Traeger-Flak: Geschoss gegen Lenkraketen */
            short k;
            obj_t *m = &objs[o->hp < 0 ? 0 : o->hp];
            if (o->hp >= 0 && m->type == O_GMISSILE) {   /* nachsteuern */
                short dx = m->x + 4 - o->x, dy = m->y + 1 - o->y;
                short adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
                short dist = (adx > ady ? adx + ady / 2 : ady + adx / 2) + 1;
                if (dist < 12) {
                    explode_at(m->x - 4, m->y - 7, 0); sfx_explo(20);
                    m->type = O_NONE; o->type = O_NONE;
                    show_msg("TR\x8eGER-FLAK: RAKETE ABGESCHOSSEN", 60);
                    break;
                }
                o->vx = (short)((s32)dx * 160 / dist); o->vy = (short)((s32)dy * 160 / dist);
            } else o->hp = -1;
            o->fx += o->vx; o->fy += o->vy;
            o->x += o->fx >> 4; o->fx &= 15;
            o->y += o->fy >> 4; o->fy &= 15;
            if (--o->t <= 0) { o->type = O_NONE; break; }
            for (k = 0; k < MAXOBJ; k++) {
                obj_t *e = &objs[k];
                if (e->type == O_GMISSILE && overlap(o->x - 2, o->y - 2, 7, 7, e->x, e->y, e->w, e->h)) {
                    explode_at(e->x - 4, e->y - 7, 0);
                    e->type = O_NONE; o->type = O_NONE;
                    show_msg("TR\x8eGER-FLAK: RAKETE ABGESCHOSSEN", 60);
                    break;
                }
            }
            break;
        }
        case O_PALACE:
        case O_CASTLE:  /* beschaedigt: Rauch steigt auf, mehr je Treffer */
            if (o->hp < 5 && ((frame + i) & 3) == 0 && rndr(5) < 5 - o->hp && sx > -8 && sx < 320) {
                obj_t *sm = new_obj(O_SMOKE, o->x + 6 + rndr(o->w - 12), o->y + 10 + rndr(16));
                if (sm) sm->t = 16;
            }
            break;
        case O_TOWER:   /* beschaedigtes Hochhaus raucht */
            if (o->hp < 3 && ((frame + o->x) & 7) == 0 && sx > -8 && sx < 320) {
                obj_t *sm = new_obj(O_SMOKE, o->x + 2 + rndr(o->w - 8), o->y + (o->hp == 1 ? o->h / 3 - 6 : 0));
                if (sm) sm->t = 16;
            }
            break;
        case O_DEBRIS:
            o->fy += o->vy; o->vy += 3;
            o->y += o->fy >> 4; o->fy &= 15;
            if (frame & 1) o->x += o->vx;
            if (o->y >= 199 - SEA_H || (o->vy > 0 && o->y >= ground_y(o->x + 2))) o->type = O_NONE;
            break;
        case O_HOUSE:   /* Kneipe: rote Leuchtreklame flackert */
            if (o->fx == 1 && ((frame + i) & 3) == 0) o->spr = rndr(4) == 0 ? pub_off[PUB_SIGN(o->x)] : pub_on[PUB_SIGN(o->x)];
            break;
        case O_CIVIL: { /* Frauen stehen unter den Laternen, Matrosen und die Katze laufen herum */
            o->t++;
            if (o->vx && (o->t & (o->fy == 3 ? 1 : 3)) == 0) {
                short nx = o->x + o->vx;
                if (tmap[nx + 2] != T_CITY || tmap[nx + 4] != T_CITY || rndr(120) == 0) o->vx = -o->vx;
                else o->x = nx;
            }
            o->y = (short)(ground_y(o->x + 2) - o->h + 1);
            o->spr = civ_spr(o->fy, (short)(o->fy == 1 ? ((o->t + i * 37) & 64) : (o->t & 8)));
            break;
        }
        case O_CHUTE:
            if (o->fx == 2) {   /* im Wasser: Schlauchboot paddelt langsam nach links */
                short t = tmap[o->x + 6];
                o->t++;
                if ((o->t & 3) == 0) o->x--;
                if (t == T_DECK) { o->type = O_NONE; break; }   /* hinter dem Traeger */
                if (t != T_SEA) { o->fx = 1; o->t = 0; o->x += 4; o->spr = spr_walk0; o->w = 5; o->h = 6; o->y = (short)(ground_y(o->x + 2) - 5); break; }
                o->y = (short)(ground_y(o->x + 6) - 3 + ((o->t >> 4) & 1));
                o->spr = (o->t & 8) ? spr_raft1 : spr_raft0;
                break;
            }
            if (o->fx) {   /* gelandet: Pilot ohne Schirm laeuft langsam nach links aus dem Bild */
                o->t++;
                if (o->t & 1) o->x--;
                if (tmap[o->x + 2] == T_SEA) { to_raft(o); break; }
                o->y = (short)(ground_y(o->x + 2) - o->h + 1);
                o->spr = (o->t & 4) ? spr_walk1 : spr_walk0;
                break;
            }
            /* erst kurz freier Fall, dann Schirm auf, langsam sinken und pendeln */
            o->t++;
            if (o->t < 12) o->y += (o->t >> 2);
            else {
                if (o->t == 12) { o->spr = spr_chute; o->x -= 4; o->y -= 8; o->w = 12; o->h = 12; }
                if ((o->t & 3) == 0) o->y++;
                if ((o->t & 7) == 0) o->x += ((o->t >> 5) & 1) ? 1 : -1;
            }
            if (o->y + o->h >= ground_y(o->x + o->w / 2)) {
                short gx = o->x + o->w / 2;
                if (tmap[gx] == T_SEA) { o->x = gx; to_raft(o); break; }
                o->fx = 1; o->t = 0; o->x = gx - 2;
                o->spr = spr_walk0; o->w = 5; o->h = 6;
                o->y = (short)(ground_y(gx) - 5);
            }
            break;
        case O_WRECK: {
            short k = (short)(++o->t / 8);
            if (k >= SINK_N) { o->type = O_NONE; break; }
            o->spr = o->hp ? spr_cruiser_sink[k] : spr_ship_sink[k];
            if ((o->t & 7) == 0 && k < SINK_N - 2) {
                obj_t *sm = new_obj(O_SMOKE, o->x + o->w / 2 + rndr(o->w / 3), o->y + (o->hp ? 10 : 8) - k);
                if (sm) sm->t = 16;
            }
            break;
        }
        case O_MISSILE:
            o->x += o->vx;
            if (o->vy) { o->fy += o->vy; o->y += o->fy >> 4; o->fy &= 15; if (o->y + 2 >= ground_y(o->x + 4)) { explode_at(o->x - 4, o->y - 7, 0); o->type = O_NONE; } }
            break;
        case O_SHELL:
            o->fx += o->vx; o->fy += o->vy;
            o->x += o->fx >> 4; o->fx &= 15;
            o->y += o->fy >> 4; o->fy &= 15;
            if (o->hp == 2 && (o->t <= 1 || o->y >= ground_y(o->x) - 1)) {   /* Schiffsgranate auf den Traeger */
                short bx = o->x;
                o->type = O_NONE;
                if (tmap[bx] == T_DECK || tmap[bx] == T_ISLAND) car_shell_hit(bx);
                else if (tmap[bx] == T_SEA && sx > -8 && sx < 320) water_splash(bx - 8);
                break;
            }
            if (--o->t <= 0 || o->y < PF_TOP - 4) { o->type = O_NONE; break; }
            if (o->y > ground_y(o->x)) o->type = O_NONE;
            break;
        case O_ECAR:
            if (o->fy) {   /* sinkt */
                o->fy++;
                if ((o->fy & 3) == 0) o->y++;
                if ((o->fy & 7) == 0 && o->fy < 80) explode_at(o->x + 10 + rndr(o->w - 20), o->y + 4 + rndr(8), 0);
                if (o->fy > 110) o->type = O_NONE;
                break;
            }
            if (o->hp <= (level == 15 ? 8 : 6)) {
                o->spr = spr_ecar_d;
                if ((frame & 7) == 0 && sx > -20 && sx < 320) { obj_t *sm = new_obj(O_SMOKE, o->x + 20 + rndr(120), o->y + 8); if (sm) sm->t = 16; }
            }
            if (--o->t <= 0) {   /* Jets starten vom Deck */
                short k, nj = 0;
                o->t = (short)((level == 15 ? 70 : 100) + rndr(40));
                for (k = 0; k < MAXOBJ; k++) if (objs[k].type == O_JET) nj++;
                if (sx > -60 && sx < 330 && pstate == P_FLY && nj < (level == 15 ? 4 : 3)) {
                    obj_t *j = new_obj(O_JET, o->x + 100, o->y + 4);
                    if (j) { j->vx = (short)(level == 15 ? -4 : -3); j->t = 30 + rndr(30); j->fy = 0; sfx_b(6, 40, 0x400); }
                }
            }
            if (((frame + i) & 31) == 0 && sx > 0 && sx < 320 && pstate == P_FLY) {   /* Bordflak */
                short k, tx = pwx + 16, ty = py + 6;
                if (rndr(2)) for (k = 0; k < MAXOBJ; k++) if (objs[k].type == O_ALLY && objs[k].x - camx > 0 && objs[k].x - camx < 320) { tx = objs[k].x + 16; ty = objs[k].y + 6; break; }
                fire_at(o, o->x + 30, o->y + 2, tx, ty, 4, 1);
            }
            break;
        case O_ALLY: {   /* befreundeter Harrier: jagt Jets und Hubschrauber, begleitet sonst den Spieler */
            short k, tx, ty, best = 9999;
            obj_t *tg = 0;
            o->t++;
            for (k = 0; k < MAXOBJ; k++) {
                obj_t *e = &objs[k];
                if ((e->type == O_JET || e->type == O_HELI) && e->x - camx > -20 && e->x - camx < 340) {
                    short d = e->x - o->x; if (d < 0) d = -d;
                    if (d < best) { best = d; tg = e; }
                }
            }
            if (tg) { tx = tg->x + (o->x < tg->x ? -70 : 70); ty = tg->y - 2; }
            else { tx = pwx + (o->hp ? 60 : -50); ty = py + (o->hp ? 24 : -20); }
            if (ty < PF_TOP + 8) ty = PF_TOP + 8;
            if (ty > 150) ty = 150;
            if (o->x < tx - 3) { if (o->vx < 3) o->vx++; } else if (o->x > tx + 3) { if (o->vx > -3) o->vx--; } else if (o->vx) o->vx += o->vx > 0 ? -1 : 1;
            o->x += o->vx;
            if ((o->t & 1) == 0) { if (o->y < ty) o->y++; else if (o->y > ty) o->y--; }
            if (o->vx > 0) o->spr = spr_ally_r; else if (o->vx < 0) o->spr = spr_ally_l;
            if (tg && (o->t & 7) == 0) {   /* Bordkanone */
                short dy = tg->y + 3 - (o->y + 6), right = (o->spr == spr_ally_r);
                short dx = right ? tg->x - (o->x + 32) : o->x - (tg->x + tg->w);
                if (dy > -8 && dy < 8 && dx > 0 && dx < 150) {
                    obj_t *b = new_obj(O_BULLET, right ? o->x + 30 : o->x - 4, o->y + 6);
                    if (b) { b->vx = right ? 12 : -12; b->t = 16; sfx_b(1, 4, 0x48); }
                }
            }
            for (k = 0; k < MAXOBJ; k++) {   /* getroffen? */
                obj_t *e = &objs[k];
                if ((e->type == O_MISSILE || e->type == O_SHELL || e->type == O_GMISSILE || e->type == O_JET || e->type == O_HELI || e->type == O_AMINE)
                    && overlap(o->x + 3, o->y + 3, 26, 7, e->x, e->y, e->w, e->h)) {
                    if (e->type == O_JET || e->type == O_HELI) explode_at(e->x, e->y - 4, 0);
                    e->type = O_NONE;
                    if (++o->fx >= 2) ally_down(o);   /* haelt einen Treffer aus */
                    else { obj_t *sm = new_obj(O_SMOKE, o->x + 12, o->y); if (sm) sm->t = 16; show_msg("BEFREUNDETER HARRIER GETROFFEN", 60); }
                    break;
                }
            }
            break;
        }
        case O_BULLET:
            o->x += o->vx;
            if (--o->t <= 0) { o->type = O_NONE; break; }
            if (o->y + 1 > ground_y(o->x + 4)) { o->type = O_NONE; break; }
            {
                short k;
                for (k = 0; k < MAXOBJ; k++) {
                    obj_t *e = &objs[k];
                    if ((!is_enemy(e->type) && e->type != O_CHUTE && e->type != O_WHALE && e->type != O_MISSILE && e->type != O_CIVIL) || e->type == O_BUNKER) continue;
                    if (e->type == O_CHUTE && e->fx) continue;   /* gelandete Piloten nicht */
                    if (e->type == O_SUB && e->vy > 6) continue;  /* getaucht: unverwundbar */
                    if (e->type == O_ECAR) {   /* je sechs Kanonentreffer ein Schadenspunkt */
                        if (e->fy || !ecar_box(e, o->x, o->y, 6, 2)) continue;
                        o->type = O_NONE;
                        if (++e->vx >= 6) { e->vx = 0; ecar_hit(e, 1, o->x); }
                        else { obj_t *st = new_obj(O_STAR, o->x, o->y - 2); if (st) st->t = 6; }
                        break;
                    }
                    if (e->type == O_MISSILE || e->type == O_GMISSILE ? overlap(o->x - 12, o->y - 2, 20, 6, e->x, e->y, e->w, e->h) : overlap(o->x, o->y, 6, 2, e->x, e->y, e->w, e->h)) {
                        o->type = O_NONE;
                        if (e->type == O_WHALE) { whale_hit(e); break; }
                        if (e->type == O_CIVIL) { civ_hit(e); break; }
                        if (e->type == O_CHUTE) {
                            obj_t *st = new_obj(O_STAR, e->x + 2, e->y + 4);
                            if (st) st->t = 8;
                            e->type = O_NONE; score += 100; hud_dirty = 2;
                            break;
                        }
                        if (e->type == O_TOWER) { tower_hit(e); break; }
                        if (e->type == O_PALACE || e->type == O_CASTLE) { obj_t *st = new_obj(O_STAR, o->x, o->y - 2); if (st) st->t = 6; break; }
                        if (--e->hp <= 0) kill_obj(e);
                        else { obj_t *st = new_obj(O_STAR, o->x, o->y - 2); if (st) st->t = 6; }
                        break;
                    }
                }
            }
            break;
        case O_BOMB:
            o->fy += 5;
            o->y += o->fy >> 4;
            o->x += o->vx;
            {   /* Bombe trifft Flugzeug oder Hubschrauber */
                short k;
                for (k = 0; k < MAXOBJ; k++) {
                    obj_t *e = &objs[k];
                    if ((e->type == O_JET || e->type == O_HELI) && overlap(o->x, o->y, o->w, o->h, e->x, e->y, e->w, e->h)) {
                        o->type = O_NONE; kill_obj(e); hud_dirty = 2; break;
                    }
                    if (e->type == O_ECAR && !e->fy && ecar_box(e, o->x, o->y, o->w, o->h)) {
                        o->type = O_NONE; ecar_hit(e, 2, o->x + 2); break;
                    }
                    /* feindliche Raketen: etwas groesseres Fenster, sie sind schnell und duenn */
                    if ((e->type == O_MISSILE || e->type == O_GMISSILE) && overlap(o->x - 3, o->y - 4, o->w + 6, o->h + 8, e->x, e->y, e->w, e->h)) {
                        o->type = O_NONE; kill_obj(e); hud_dirty = 2; break;
                    }
                }
                if (o->type == O_NONE) break;
            }
            if (o->y + 3 >= ground_y(o->x + 2)) {
                short k, bx = o->x + 2, sea = (tmap[bx] == T_SEA), hit = 0;
                o->type = O_NONE;
                if (tmap[bx] == T_BRIDGE) destroy_bridge(bx);
                if (tmap[bx] == T_DECK || tmap[bx] == T_ISLAND) carrier_hit(bx);
                if (!sea) explode_at(bx - 8, ground_y(bx) - 12, 0);
                for (k = 0; k < MAXOBJ; k++)
                    if (objs[k].type == O_WHALE && bx > objs[k].x - 4 && bx < objs[k].x + objs[k].w + 4) { whale_hit(&objs[k]); sea = 0; }
                if (depot_ok && bx > depot_x - 6 && bx < depot_x + 41) { depot_blast(0); hit = 1; }
                for (k = 0; k < MAXOBJ; k++) {   /* eigene geparkte Harrier */
                    obj_t *e = &objs[k];
                    if (e->type == O_PARKED && bx > e->x - 6 && bx < e->x + e->w + 6) {
                        hit = 1;
                        explode_at(e->x + 8, e->y - 6, 1);
                        e->type = O_NONE;
                        score = score > 1000 ? score - 1000 : 0;
                        hud_dirty = 2;
                        show_msg("EIGENEN HARRIER ZERST\x99RT! -1000", 100);
                    }
                }
                for (k = 0; k < MAXOBJ; k++) {
                    obj_t *e = &objs[k];
                    if (!is_ground(e->type)) continue;
                    if (e->type == O_SUB && e->vy > 6) continue;   /* getaucht: unverwundbar */
                    if (bx > e->x - 10 && bx < e->x + e->w + 10 && e->y + e->h > ground_y(bx) - 16) {
                        hit = 1;
                        if (e->type == O_BUNKER && --e->hp > 0) continue;
                        if (e->type == O_TOWER) { tower_hit(e); continue; }
                        if (e->type == O_PALACE || e->type == O_CASTLE) { landmark_hit(e, bx); continue; }
                        sea = 0;
                        if (e->type == O_CRUISER) { e->hp -= 3; if (e->hp > 0) { explode_at(bx - 8, e->y - 6, 1); continue; } }
                        kill_obj(e);
                    }
                }
                for (k = 0; k < MAXOBJ; k++) {   /* gelandete Piloten (zu Fuss oder im Boot) */
                    obj_t *e = &objs[k];
                    if (e->type == O_CIVIL && bx > e->x - 10 && bx < e->x + e->w + 10) { civ_hit(e); hit = 1; continue; }
                    if (e->type == O_CHUTE && e->fx && bx > e->x - 8 && bx < e->x + e->w + 8) {
                        explode_at(e->x + e->w / 2 - 8, e->y - 8, 0);
                        e->type = O_NONE; score += 100; hud_dirty = 2; hit = 1;
                    }
                }
                if (sea) water_splash(bx - 8);
                else if (!hit) make_crater(bx);
            }
            break;
        case O_SPLASH:   /* fy 0: Fontaene, fy 1: Blas des Wals */
            o->t++;
            if (o->fy == 0) {
                short k = (short)(o->t / 3);
                if (k >= 4) { o->type = O_NONE; break; }
                o->spr = k == 0 ? spr_splash0 : k == 1 ? spr_splash1 : k == 2 ? spr_splash2 : spr_splash3;
            } else {
                short k = (short)(o->t / 3);
                if (k >= 8) { o->type = O_NONE; break; }
                o->spr = (k == 0 || k == 7) ? spr_spout0 : (k == 1 || k == 6) ? spr_spout1 : spr_spout2;
            }
            break;
        case O_WHALE: {
            short base = 199 - SEA_H - 8;
            o->t++;
            if (o->t < 16) o->y = (short)(base + (16 - o->t) * 10 / 16);
            else if (o->t < 100) o->y = base + ((o->t >> 4) & 1);   /* leichtes Wiegen */
            else if (o->t < 118) o->y = (short)(base + (o->t - 100) * 10 / 16);
            else { o->type = O_NONE; break; }
            if (o->t == 2 || o->t == 100) sfx_b(7, 30, 0x300);       /* Blubbern beim Auf- und Abtauchen */
            if (o->t == 22 || o->t == 64) {                          /* Blas */
                obj_t *sp = new_obj(O_SPLASH, o->x + 4, base - 13);
                if (sp) { sp->fy = 1; sp->spr = spr_spout0; }
                blow_t = 26;
            }
            break;
        }
        case O_EXPLO:
            o->t++;
            if (o->t >= 16) o->type = O_NONE;
            else if (o->t >= 0) o->spr = (o->t < 3) ? spr_explo0 : (o->t < 7) ? spr_explo1 : (o->t < 11) ? spr_explo2 : spr_explo3;
            break;
        case O_STAR:
            if (--o->t <= 0) o->type = O_NONE;
            break;
        }
        /* Harrier fliegt durch einen Fallschirm: der Schirm faellt in sich zusammen, weg */
        if (o->type == O_CHUTE && !o->fx && pstate == P_FLY && overlap(pwx + 3, py + 1, 26, 10, o->x, o->y, o->w, o->h)) {
            obj_t *sm = new_obj(O_SMOKE, o->x + 2, o->y + 2);
            if (sm) sm->t = 10;
            sm = new_obj(O_STAR, o->x + 4, o->y + 6);
            if (sm) sm->t = 6;
            o->type = O_NONE;
            sfx_knack();
            continue;
        }
        if (o->type == O_ECAR && !o->fy && pstate == P_FLY && !invul && ecar_box(o, pwx + 3, py + 3, 26, 7)) crash();
        /* Treffer auf den Spieler */
        if (o->type != O_NONE && pstate == P_FLY && !invul &&
            (o->type == O_JET || o->type == O_HELI || o->type == O_MISSILE || o->type == O_SHELL || o->type == O_AMINE || o->type == O_GMISSILE
             || o->type == O_TOWER || o->type == O_HOUSE || o->type == O_PALACE || o->type == O_CASTLE)) {
            if (overlap(pwx + 3, py + 3, 26, 7, o->x, o->y, o->w, o->h)) {
                if (o->type == O_JET || o->type == O_HELI || o->type == O_AMINE || o->type == O_GMISSILE || o->type == O_TOWER || o->type == O_HOUSE) kill_obj(o);
                else o->type = O_NONE;
                crash();
            }
        }
    }
    whale_maybe();
    carrier_flak();
    if (battle && !battle_msg && goal_x0 - camx < 700) { battle_msg = 1; show_msg("SEESCHLACHT! VERTEIDIGE DEINEN TR\x8eGER!", 140); }
#ifdef TESTFLAK
    if ((frame % 90) == 0 && pstate == P_FLY) { obj_t *m = new_obj(O_GMISSILE, camx + 4, py + 30); if (m) { m->vx = 30; m->vy = 0; m->t = 170; } }
#endif
    /* Luftgegner */
    if (pstate == P_FLY && camx > 200 && camx < LEVEL_PX - 700) {
        if (--air_timer <= 0) {
            spawn_air();
            air_timer = (short)(170 - level * 20 + rndr(120));
            if (air_timer < 50) air_timer = 50;
        }
    }
}

/* ---------------- Eingabe ---------------- */
static short in_up, in_down, in_left, in_right, in_fire, in_bomb;
static void read_input(void)
{
    u8 j = (u8)(joy1 | joy0);
    in_up = (j & 1) || keytab[0x48];
    in_down = (j & 2) || keytab[0x50];
    in_left = (j & 4) || keytab[0x4b];
    in_right = (j & 8) || keytab[0x4d];
    /* Kanone: Feuer 1 oder Control; Bombe: Feuer 2 (Hatari meldet die zweite Joysticktaste als Leertaste),
       Leertaste, B oder Alternate */
    in_fire = (j & 0x80) || keytab[0x1d];
    in_bomb = keytab[0x39] || keytab[0x30] || keytab[0x38];
}

static short landing_zone(short x0, short x1)
{
    return pwx + 4 >= x0 && pwx + 28 <= x1;
}

static void update_player(void)
{
    static short spdcool;
    short gy, i;
    if (invul) invul--;
    if (pstate == P_CRASH) {
        if (--ptimer <= 0) {
            if (--lives <= 0) { pstate = P_OVER; ptimer = 150; show_msg("SPIEL VORBEI", 150); }
            else respawn();
            hud_dirty = 2;
        }
        return;
    }
    if (pstate == P_DONE || pstate == P_OVER) { if (ptimer > 0) ptimer--; return; }

    /* Geschwindigkeit */
    if (spdcool) spdcool--;
    else if (pstate == P_FLY) {
        /* vier feste Stufen (rueckwaerts, Schweben, Reiseflug, Vollgas) wie bis 0.11 */
        if (in_right && speed < 2) { speed++; spdcool = 12; hud_dirty = 2; }
        if (in_left && speed > -1) { speed--; spdcool = 12; hud_dirty = 2; }
        vel = (s16)(speed * 16);
    }
    /* Hoehe */
    if (pstate == P_FLY) {
        if (fuel <= 0) { py += 2; }
        else {
            if (in_up && py > PF_TOP + 2) py -= 2;
            if (in_down) py += 2;
        }
    } else if (pstate == P_DECK || pstate == P_LANDED) {
        if (in_up && fuel > 0) { pstate = P_FLY; py -= 2; show_msg(0, 0); att_done = 0; }
    }

    /* Vorwaerts */
    if (pstate == P_FLY) {
        short step, want = vel < 0 ? 16 : 40 + vel * 5 / 2;
        if (want > 150) want = 150;
        pacc += vel; step = (short)(pacc / 8); pacc -= (short)(step * 8);
        pwx += step;
        if (pwx > LEVEL_PX - 40) pwx = LEVEL_PX - 40;
        if (pwx < camx + 4) pwx = camx + 4;
        if (pdesired < want) pdesired += 2;
        else if (pdesired > want) pdesired -= 2;
        if (pwx - pdesired > camx) camx = pwx - pdesired;
        if (camx > LEVEL_PX - 320) camx = LEVEL_PX - 320;
        camx &= ~1;
        /* Treibstoff */
        fuel -= (vel > 0 && vel <= 24) ? 2 : (vel > 40 ? 4 : 3);
        if (fuel < 0) fuel = 0;
        if (fuel < 900 && (frame & 63) == 0) sfx_b(4, 30, 0x200);
        if ((frame & 15) == 0) hud_dirty = 2;
    }
    px = pwx - camx;

    /* Waffen */
    if (firecool) firecool--;
    if (bombcool) bombcool--;
    if (pstate == P_FLY) {
        if (in_fire && !firecool && ammo > 0) {
            obj_t *b = new_obj(O_BULLET, pwx + 30, py + 7);
            if (b) { b->vx = (short)(speed * 2 + 10); b->t = 22; ammo--; firecool = 3; sfx_b(1, 6, 0x40); hud_dirty = 2; }
        }
        if (in_bomb && !bombcool && bombs > 0) {
            obj_t *b = new_obj(O_BOMB, pwx + 14, py + 11);
            if (b) { b->vx = (short)(speed * 2); bombs--; bombcool = 10; sfx_b(2, 40, 0x50); hud_dirty = 2; }
        }
    }

    /* Bodenberuehrung */
    if (pstate == P_FLY) {
        short low = 999;
        for (i = 3; i <= 29; i += 13) {
            gy = ground_y(pwx + i);
            if (gy < low) low = gy;
        }
        if (py + 11 >= low) {
            short on_pad = pwx + 6 >= pad_x0 && pwx + 26 <= pad_x1
                           && !((hcut[pwx + 6] | hcut[pwx + 16] | hcut[pwx + 26]) & 0x80);
            short on_deck = (landing_zone(deck_x0, deck_x0 + 96) || landing_zone(goal_x0, goal_x0 + 96))
                            && tmap[pwx + 4] == T_DECK && tmap[pwx + 28] == T_DECK;
            if ((on_pad || on_deck) && speed <= 1 && !in_up) {
                speed = 0; vel = 0; pacc = 0;
                py = low - 12;
                if (on_deck && pwx > LEVEL_PX / 2 && ecar_alive) {
                    /* erst nach dem feindlichen Traeger landen: Harrier bleibt knapp ueber dem Deck */
                    pstate = P_FLY;
                    if (!msg_timer) show_msg("ERST DEN FEINDLICHEN TR\x8eGER VERSENKEN!", 80);
                } else if (on_deck && pwx > LEVEL_PX / 2) {
                    pstate = P_DONE; ptimer = 70;
                    score += 1000 + fuel / 4 + bombs * 50L;
                    show_msg("GELANDET! MISSION ERF\x9aLLT", 70);
                    sfx_b(5, 80, 0x40);
                } else {
                    pstate = P_LANDED;
                    if (on_pad && !depot_ok) show_msg("KEIN SPRIT - TANKSTELLE ZERST\x99RT", 120);
                    else show_msg("AUFTANKEN UND AUFMUNITIONIEREN", 120);
                    if (on_pad && depot_ok && !att_st && !att_done) { att_st = 1; att_x = depot_x + 26; att_done = 1; }
                }
                hud_dirty = 2;
            } else if (invul) {
                py = low - 12;
            } else {
                crash();
            }
        }
    }
    if (pstate == P_LANDED) {
        short ch = 0;
        if (fuel < FUEL_MAX && (depot_ok || pwx < LEVEL_PX / 4)) { fuel += 50; if (fuel > FUEL_MAX) fuel = FUEL_MAX; ch = 1; }
        if ((frame & 3) == 0 && bombs < BOMBS_MAX) { bombs++; ch = 1; }
        if (ammo < AMMO_MAX) { ammo += 4; if (ammo > AMMO_MAX) ammo = AMMO_MAX; ch = 1; }
        if (ch && (frame & 15) == 0) sfx_b(3, 10, 0x60);
        if (ch) hud_dirty = 2;
    }
    /* Tankwart bringt dem Piloten ein Mettbroetchen */
    if (att_st && !depot_ok) att_st = 0;
    if (att_st == 1 || att_st == 2) { if (pstate != P_LANDED) att_st = 3; }
    if (att_st == 1) {
        if (frame & 1) att_x++;
        if (att_x >= pwx - 7) { att_st = 2; att_t = 60; show_msg(wx_night ? "KAFFEE VOM TANKWART!" : "METTBR\x99TCHEN VOM TANKWART!", 100); sfx_b(5, 20, 0x80); }
    } else if (att_st == 2) {
        if (--att_t <= 0) att_st = 3;
    } else if (att_st == 3) {
        if (frame & 1) att_x--;
        if (att_x <= depot_x + 26) att_st = 0;
    }
    /* Triebwerkston */
    /* Triebwerk: im Schwebeflug am lautesten, schneller = hoeher; am Boden Leerlauf */
    if (pstate == P_FLY) {
        snd_engine_target = (u16)(vel < 0 ? 0x1c0 : vel == 0 ? 0x180 : 0x168 - vel * 3);
        snd_engine_vol = (u8)(vel == 0 || vel > 40 ? 12 : 11);
        snd_engine_noise = (u8)(vel > 40 ? 2 : vel > 16 ? 3 : 5);
    } else if (pstate == P_CRASH || pstate == P_OVER || pstate == P_DONE) {
        snd_engine_vol = 0;
    } else {
        snd_engine_target = 0x2c0; snd_engine_vol = 8; snd_engine_noise = 8;
    }
}

/* ---------------- Zeichnen ---------------- */
static u8 hud_ch[2][40], hud_fg[2][40];
static u8 hud_pch[2][2][40], hud_pfg[2][2][40];
static void hud_put(short row, short cx, const char *t, short fg)
{
    while (*t && cx < 40) { hud_ch[row][cx] = (u8)*t++; hud_fg[row][cx++] = (u8)fg; }
}
static void hud_invalidate(void)
{
    short i, j, k;
    for (k = 0; k < 2; k++) for (j = 0; j < 2; j++) for (i = 0; i < 40; i++) hud_pch[k][j][i] = 0xff;
}
static void draw_hud(u8 *scr)
{
    char buf[12];
    short i, bar, row;
    hud_put(0, 0, "PUNKTE ", 13);
    num_str(buf, score, 6);
    hud_put(0, 7, buf, 9);
    hud_put(0, 13, " LEVEL ", 13);
    if (level >= 10) {   /* zweistellig: TEMPO ruekt ohne Leerzeichen an die Anzeige */
        buf[0] = (char)('0' + (level / 10) % 10); buf[1] = (char)('0' + level % 10); buf[2] = 0;
        hud_put(0, 20, buf, 9);
        hud_put(0, 22, " TEMPO", 13);
    } else {
        buf[0] = (char)('0' + level); buf[1] = 0;
        hud_put(0, 20, buf, 9);
        hud_put(0, 21, " TEMPO ", 13);
    }
    hud_put(0, 28, speed < 0 ? "< " : speed == 0 ? "--" : speed == 1 ? "> " : ">>", 12);
    hud_put(0, 30, " LEBEN", 13);
    if (lives <= 4) {
        for (i = 0; i < 4; i++) { hud_ch[0][36 + i] = (u8)(i < lives ? 3 : ' '); hud_fg[0][36 + i] = 12; }
    } else {   /* ab 5 Leben: Symbol und Zahl */
        short l = lives > 99 ? 99 : lives;
        hud_ch[0][36] = 3; hud_ch[0][37] = 'x';
        hud_ch[0][38] = (u8)(l >= 10 ? '0' + l / 10 : '0' + l % 10);
        hud_ch[0][39] = (u8)(l >= 10 ? '0' + l % 10 : ' ');
        for (i = 0; i < 4; i++) hud_fg[0][36 + i] = 12;
    }
    hud_put(1, 0, "SPRIT ", 13);
    bar = (short)((s32)fuel * 12 / FUEL_MAX);
    if (fuel > 0 && bar == 0) bar = 1;
    for (i = 0; i < 12; i++) { hud_ch[1][6 + i] = (u8)(i < bar ? 1 : 2); hud_fg[1][6 + i] = (u8)(fuel < 1200 ? 11 : 4); }
    hud_put(1, 18, "  BOMBEN ", 13);
    num_str(buf, bombs, 2);
    hud_put(1, 27, buf, 9);
    hud_put(1, 29, "  MUN ", 13);
    num_str(buf, ammo, 3);
    hud_put(1, 35, buf, 9);
    hud_put(1, 38, "  ", 9);
    for (row = 0; row < 2; row++)
        for (i = 0; i < 40; i++)
            if (hud_pch[backbuf][row][i] != hud_ch[row][i] || hud_pfg[backbuf][row][i] != hud_fg[row][i]) {
                hud_pch[backbuf][row][i] = hud_ch[row][i];
                hud_pfg[backbuf][row][i] = hud_fg[row][i];
                put_char(scr, i, (short)(row * 8), hud_ch[row][i], hud_fg[row][i], 10);
            }
}


static void draw_frame(u8 *scr)
{
    short i, c0, s;
    cur_dirty = dirty[backbuf];
    TM(3);
    if (full_clear) {
        full_clear--;
        fast_clear(scr + PF_TOP * 160, (long)(TERR_Y - PF_TOP) * 160);
        for (i = 0; i < 200; i++) cur_dirty[i] = 0;
    } else {
        short y = PF_TOP;
        while (y < TERR_Y) {
            if (cur_dirty[y]) {
                short y0 = y;
                while (y < TERR_Y && cur_dirty[y]) cur_dirty[y++] = 0;
                fast_clear(scr + y0 * 160, (long)(y - y0) * 160);
            } else y++;
        }
    }
    c0 = (short)((camx >> 4) % RING);
    s = (short)((camx & 15) >> 1);
    TM(4);
    blit_rows(scr + TERR_Y * 160, &vbuf[s][0][c0 * 4], TERR_H, RINGW * 8);
    TM(5);
    /* Bodenobjekte zuerst, dann Luft */
    PF(0, ({
#ifndef NOSTARS
    if (wx_night) {   /* Mond und Sterne ganz hinten */
        static const short stx[10] = {12, 47, 95, 130, 171, 205, 238, 270, 299, 318}, sty[10] = {30, 52, 22, 64, 40, 70, 26, 58, 34, 48};
        if (!wx_fog) {
            short sx0 = (short)(camx >> 1) % 320, tw = (short)((frame >> 3) & 0x3fff) % 7;
            for (i = 0; i < 10; i++) {
                short x = stx[i] - sx0;
                if (x < 0) x += 320;
                if (++tw == 7) tw = 0;
                if (tw) { plot(scr, x, sty[i], 9); cur_dirty[sty[i]] = 1; }
            }
        }
        draw_spr(scr, spr_moon, (short)(250 - ((camx >> 5) % 360)), 26);
    }
#endif
    }));
    for (i = 0; i < MAXOBJ; i++) {
        obj_t *o = &objs[i];
        if (o->type == O_PALACE || o->type == O_CASTLE) draw_landmark(scr, o);
        else if (o->type == O_SUB) {
            spr_ymax = 199 - SEA_H + 1;
            draw_spr(scr, o->spr, o->x - camx, o->y + o->vy);
            spr_ymax = 200;
            if (o->vy > 8) draw_spr(scr, spr_peri, o->x - camx + 14, 199 - SEA_H - 4);
        }
        else if (o->type == O_ECAR) {
            spr_ymax = 199 - SEA_H + 1;
            draw_spr(scr, o->spr, o->x - camx, o->y);
            spr_ymax = 200;
        }
        else if (is_ground(o->type)) draw_spr(scr, o->spr, o->x - camx, o->y);
    }
    if (att_st) {
        const u16 *c0 = wx_night ? spr_attc0 : spr_att0, *c1 = wx_night ? spr_attc1 : spr_att1;
        const u16 *a = att_st == 2 ? spr_att2 : att_st == 1 ? ((att_x & 4) ? c1 : c0) : ((att_x & 4) ? spr_att3 : spr_att2);
        if (att_st == 2 && att_t > 30) a = c0;
        draw_spr(scr, a, att_x - camx, ground_y(att_x + 2) - 6);
    }
    draw_carrier_sink(scr);
    for (i = 0; i < MAXOBJ; i++) {
        obj_t *o = &objs[i];
        if (o->type == O_WHALE) {
            spr_ymax = 199 - SEA_H + 1;
            draw_spr(scr, o->spr, o->x - camx, o->y);
            spr_ymax = 200;
        } else if (o->type != O_NONE && o->type != O_ECAR && !is_ground(o->type) && !(o->type == O_EXPLO && o->t < 0))
            draw_spr(scr, o->spr, o->x - camx, o->y);
    }
    /* Wolken mit halber Geschwindigkeit (Parallaxe), vor den Gegnern */
    draw_bolt(scr);
    PF(1, ({
#ifndef NOFOGB
    if (wx_fog) {   /* Nebelbaenke, gerastert: Dahinterliegendes scheint durch */
        static const short fx[3] = {0, 220, 430}, fy[3] = {98, 116, 90};
        for (i = 0; i < 3; i++) {
            short x = (short)(((fx[i] - ((camx * 3) >> 2)) % 640 + 640) % 640) - 80;
            draw_mono(scr, spr_fog0, x, fy[i]);
        }
    }
#endif
    }));
    PF(2, ({
    for (i = 0; i < wx_ncloud; i++) {
        static const short cx[8] = {40, 210, 390, 520, 130, 300, 470, 600}, cy[8] = {30, 72, 46, 100, 56, 22, 84, 38};
        short x = (short)(((cx[i] - (camx >> 1)) % 640 + 640) % 640) - 64;
        draw_spr(scr, wx_dark ? ((i & 1) ? spr_cloud3 : spr_cloud2) : ((i & 1) ? spr_cloud1 : spr_cloud0), x, cy[i]);
    }
    }));
    if ((wx_night || wx_fog) && pstate == P_FLY && speed >= 0 && speed <= 1) {   /* Landescheinwerfer */
        short gy = ground_y(pwx + 18), ty = py + 11;
        if (gy - ty < 52 && gy > ty) {
            spr_ymax = gy;
            draw_spr(scr, spr_beam, px + 2, ty);
            spr_ymax = 200;
            if (gy - ty < 51) draw_spr(scr, spr_spot, px, gy - 2);
        }
    }
    if (pstate != P_CRASH && pstate != P_OVER && !(invul & 4)) {
        draw_spr(scr, spr_harrier, px, py);
        /* Duesenstrahl beim Schweben */
        if (pstate == P_FLY && speed == 0 && (frame & 1)) {
            draw_spr(scr, spr_shell, px + 12, py + 12);
            draw_spr(scr, spr_shell, px + 16, py + 12);
        }
    }
    if (msg_timer > 0 && msg) {
        short l = 0;
        while (msg[l]) l++;
        put_text(scr, (short)(20 - l / 2), 60, msg, (frame & 8) ? 9 : 12, -1);
        mark_rows(60, 8);
    }
    if (hud_dirty > 0) { draw_hud(scr); hud_dirty--; }
}

static void set_screen_hw(u8 *p)
{
    u32 a = (u32)p;
    *(volatile u8 *)0xffff8201 = (u8)(a >> 16);
    *(volatile u8 *)0xffff8203 = (u8)(a >> 8);
}

static u32 last_vbl;
static short vbl_avg16 = 43, last_fv = 2, tick_acc;
static u32 tick_vbl;
#define TICK16 44   /* ein Spielschritt = 44/16 VBL (wie ein Bild bei klarem Wetter bisher) */
static short dbg_on, dbg_max, dbg_show, dbg_lmax, dbg_lshow;
static void flip(void)
{
    u32 v;
    {   /* Last messen: Zeilen seit Bildbeginn */
        u32 va = ((u32)*(volatile u8 *)0xffff8205 << 16) | ((u32)*(volatile u8 *)0xffff8207 << 8) | *(volatile u8 *)0xffff8209;
        u32 base = (u32)screens[backbuf ^ 1];
        short line = (va > base && va < base + 32000) ? (short)((va - base) / 160 + 63) : (va >= base + 32000 ? 263 : 0);
        short used = (short)((vbl_count - last_vbl) * 313 + line);
        if (used > dbg_lmax) dbg_lmax = used;
    }
    set_screen_hw(screens[backbuf]);
    v = vbl_count;
    while (vbl_count == v) ;
    while (vbl_count < last_vbl + 2) ;
    if ((short)(vbl_count - last_vbl) > dbg_max) dbg_max = (short)(vbl_count - last_vbl);
    {   /* Tempoausgleich: dauern Bilder laenger (Nebel, Nacht, viel los), fliegt der Harrier je Bild
           entsprechend weiter, damit er ueberall gleich schnell ist. vbl_avg16 = mittlere VBLs je Bild * 16 */
        short fv = (short)(vbl_count - last_vbl);
        if (fv > 15) fv = 15;
        vbl_avg16 += (short)((fv * 16 - vbl_avg16) >> 3);
        last_fv = fv;
    }
    if ((frame & PERFWIN) == 0) { static u32 lv; dbg_show = dbg_max * 100 + (short)((vbl_count - lv) * 10 / (PERFWIN + 1)); lv = vbl_count; dbg_max = 0; dbg_lshow = dbg_lmax; dbg_lmax = 0; }
    last_vbl = vbl_count;
    backbuf ^= 1;
}

static void setup_raster(void)
{
    static const u16 sky[] = {
        0x000, 0x000, 0x013, 0x013, 0x024, 0x124, 0x125, 0x135, 0x136, 0x146,
        0x246, 0x247, 0x257, 0x257, 0x357, 0x367, 0x367, 0x467, 0x467, 0x477,
        0x477, 0x577, 0x577, 0x577, 0x577, 0x577, 0x577, 0x577, 0x577, 0x577 };
    short i;
    for (i = 0; i < 30; i++) raster_tab[i] = sky[i];
}

static void wait_release(void)
{
    while (keytab[0x39] || keytab[0x1c] || (joy1 & 0x80) || (joy0 & 0x80)) ;
}

/* ---------------- Bestenliste laden/speichern ---------------- */
static void hs_load(void)
{
    u8 buf[44];
    short h = f_open(hs_file, 0), i;
    if (h < 0) return;
    if (f_read(h, 44L, buf) == 44 && buf[0] == 'H' && buf[1] == 'S' && buf[2] == 'S' && buf[3] == 'T') {
        for (i = 0; i < 5; i++) {
            const u8 *p = buf + 4 + i * 8;
            short k;
            hs[i].score = ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
            for (k = 0; k < 3; k++) hs[i].name[k] = (char)((p[4 + k] >= ' ' && p[4 + k] < 127) ? p[4 + k] : ' ');
            hs[i].name[3] = 0;
        }
    }
    f_close(h);
}

static void hs_save(void)
{
    u8 buf[44];
    short h, i;
    buf[0] = 'H'; buf[1] = 'S'; buf[2] = 'S'; buf[3] = 'T';
    for (i = 0; i < 5; i++) {
        u8 *p = buf + 4 + i * 8;
        p[0] = (u8)(hs[i].score >> 24); p[1] = (u8)(hs[i].score >> 16);
        p[2] = (u8)(hs[i].score >> 8); p[3] = (u8)hs[i].score;
        p[4] = (u8)hs[i].name[0]; p[5] = (u8)hs[i].name[1]; p[6] = (u8)hs[i].name[2]; p[7] = 0;
    }
    h = f_create(hs_file);
    if (h < 0) return;
    f_write(h, 44L, buf);
    f_close(h);
}

/* ---------------- Titelbild ---------------- */
static COLD void title_head(u8 *scr)
{
    fast_clear(scr, 32000L);
    HW_PAL[14] = 0x600; HW_PAL[1] = 0x500;   /* Tiefrot fuer "ST"; das Spiel setzt die Palette neu */
    put_big(scr, 48, 20, "HARRIER", 4, 3, 12, 11);
    /* STrike: "ST" gross in Tiefrot mittig unter HARRIER, "rike" als um 20 Grad gekippte Banderole ueber der rechten unteren Ecke */
    put_big(scr, 131, 50, "ST", 4, 3, 10, 10);
    put_big(scr, 128, 47, "ST", 4, 3, 14, 1);   /* Farben 14/1 im Titel umbelegt */
    fill_rect(scr, 128, 73, 64, 2, 12);
    put_band(scr, 177, 70, "rike", 12, 6, 10);
    put_text(scr, 1, 4, "NEBELSOFT", 12, -1);
    put_text(scr, 11, 4, "forever", 9, -1);
    put_text(scr, 27, 4, "VERSION " HS_VERSION, 13, -1);
#ifdef HS_TESTBUILD
    put_text(scr, 22, 4, hs_testmark + 3, 11, -1);
#endif
}

static COLD void title_static(u8 *scr, short page)
{
    title_head(scr);
    if (page == 0) {
        put_text(scr, 2, 96, "JOYSTICK / CURSORTASTEN:", 12, -1);
        put_text(scr, 3, 106, "HOCH/RUNTER   STEIGEN / SINKEN", 9, -1);
        put_text(scr, 3, 114, "RECHTS/LINKS  TEMPO (BIS R\x9a" "CKW\x8eRTS)", 9, -1);
        put_text(scr, 3, 122, "FEUER / CTRL  BORDKANONE", 9, -1);
        put_text(scr, 3, 130, "FEUER 2/SPACE BOMBE (AUCH B / ALT)", 9, -1);
        put_text(scr, 3, 138, "P PAUSE   ESC ENDE   M MUSIK", 13, -1);
        put_text(scr, 1, 150, "VOM TR\x8eGER STARTEN, ZIELE ZERST\x99REN,", 4, -1);
        put_text(scr, 1, 158, "IN DER BASIS TANKEN, AM ZIEL AUF DEM", 4, -1);
        put_text(scr, 1, 166, "TR\x8eGER LANDEN: TEMPO 0, LANGSAM SINKEN.", 4, -1);
    } else {
        short i;
        char buf[8];
        put_text(scr, 13, 100, "BESTENLISTE", 12, -1);
        for (i = 0; i < 5; i++) {
            short y = 116 + i * 12;
            buf[0] = (char)('1' + i); buf[1] = '.'; buf[2] = 0;
            put_text(scr, 11, y, buf, 13, -1);
            put_text(scr, 15, y, hs[i].name, i == 0 ? 12 : 9, -1);
            num_str(buf, hs[i].score, 6);
            put_text(scr, 21, y, buf, i == 0 ? 12 : 9, -1);
        }
    }
}

static short music_wanted = 1;
static COLD short title(void)
{
    u8 *scr;
    short hx = -40, k, page = 1, pt = 0;   /* zuerst die Bestenliste */
    wait_release();
    cur_dirty = 0;
    title_static(screens[0], page);
    title_static(screens[1], page);
    if (music_wanted) music_start();
    for (;;) {
        scr = screens[backbuf];
        if (++pt == (page ? 150 : 200)) {   /* Seite wechseln: Anleitung / Bestenliste */
            pt = 0; page ^= 1;
            title_static(screens[0], page);
            title_static(screens[1], page);
        }
        fast_clear(scr + 176 * 160, 14 * 160L);
        fast_clear(scr + 190 * 160, 10 * 160L);
        draw_spr(scr, spr_harrier, hx, 177);
        if (frame & 16) put_text(scr, 8, 190, "FEUER ODER SPACE: START", 11, -1);
        frame++;
        hx += 3; if (hx > 340) hx = -40;
        flip();
        rnd();
        if (keytab[0x32]) {   /* M: Musik an/aus */
            music_wanted ^= 1;
            if (music_wanted) music_start(); else music_stop();
            while (keytab[0x32]) ;
        }
        if (keytab[1]) { music_stop(); return 0; }
        k = keytab[0x39] || keytab[0x1c] || (joy1 & 0x80) || (joy0 & 0x80);
        if (k) { rnd_state ^= (u16)vbl_count; music_stop(); return 1; }
    }
}

/* Namenseingabe fuer die Bestenliste: Joystick hoch/runter waehlt den Buchstaben,
   Feuer/rechts bestaetigt, links geht zurueck; Buchstabentasten und Return gehen auch. */
static const char key_chars[] = "QWERTZUIOP....ASDFGHJKL.....YXCVBNM";   /* ab Scancode 0x10 (deutsche Tastatur) */
static COLD void enter_name(short slot)
{
    char nm[4] = "A  ";
    short pos = 0, cool = 0, i;
    u8 lk = 0;
    wait_release();
    last_key = 0;
    if (music_wanted) music_start();
    for (i = 0; i < 2; i++) {
        title_head(screens[i]);
        put_text(screens[i], 11, 100, "NEUER REKORD!", 12, -1);
        put_text(screens[i], 4, 160, "HOCH/RUNTER: BUCHSTABE W\x8eHLEN", 9, -1);
        put_text(screens[i], 4, 170, "FEUER/RECHTS: WEITER  LINKS: ZUR\x9a" "CK", 9, -1);
        put_text(screens[i], 4, 180, "ODER NAME TIPPEN UND RETURN", 9, -1);
    }
    while (pos < 3) {
        u8 *scr = screens[backbuf];
        u8 j = (u8)(joy1 | joy0);
        short up = (j & 1) || keytab[0x48], dn = (j & 2) || keytab[0x50];
        short rt = (j & 8) || keytab[0x4d] || (j & 0x80) || keytab[0x39];
        short lt = (j & 4) || keytab[0x4b] || keytab[0x0e];
        char buf[8];
        fast_clear(scr + 116 * 160, 30 * 160L);
        put_text(scr, 12, 118, "NAME:", 13, -1);
        for (i = 0; i < 3; i++)
            put_big(scr, 152 + i * 24, 116, (char[]){nm[i] == ' ' ? '_' : nm[i], 0}, 2, 2,
                    (i == pos && (frame & 8)) ? 11 : 9, (i == pos && (frame & 8)) ? 11 : 13);
        num_str(buf, score, 6);
        put_text(scr, 16, 140, buf, 12, -1);
        frame++;
        flip();
        if (last_key && last_key != lk) {   /* direkt getippt */
            u8 sc = last_key;
            last_key = 0;
            if (sc == 0x1c || sc == 0x72) break;
            if (sc >= 0x10 && sc < 0x10 + sizeof(key_chars) - 1 && key_chars[sc - 0x10] != '.') {
                nm[pos++] = key_chars[sc - 0x10];
                if (pos < 3) nm[pos] = ' ';
                continue;
            }
        }
        if (cool) { cool--; continue; }
        if (up) { nm[pos] = (char)(nm[pos] == 'Z' ? ' ' : nm[pos] == ' ' ? 'A' : nm[pos] + 1); cool = 4; }
        else if (dn) { nm[pos] = (char)(nm[pos] == 'A' ? ' ' : nm[pos] == ' ' ? 'Z' : nm[pos] - 1); cool = 4; }
        else if (rt) { pos++; if (pos < 3) nm[pos] = nm[pos - 1]; cool = 10; wait_release(); }
        else if (lt && pos > 0) { pos--; cool = 10; }
    }
    hs[slot].name[0] = nm[0]; hs[slot].name[1] = nm[1]; hs[slot].name[2] = nm[2]; hs[slot].name[3] = 0;
    hs_changed = 1;
    music_stop();
    wait_release();
}

static void check_highscore(void)
{
    short i, slot = -1;
    for (i = 0; i < 5; i++) if (score > hs[i].score) { slot = i; break; }
    if (slot < 0) return;
    for (i = 4; i > slot; i--) hs[i] = hs[i - 1];
    hs[slot].score = score;
    hs[slot].name[0] = hs[slot].name[1] = hs[slot].name[2] = ' '; hs[slot].name[3] = 0;
    enter_name(slot);
}

static void game(void)
{
    short paused = 0;
    lives = 5; score = 0; level = 1; next_bonus = 10000;
#ifdef TESTSCORE
    lives = 1; score = TESTSCORE;
#endif
#ifdef TESTLEVEL
    level = TESTLEVEL;
#endif
    next_bonus = (score / 10000 + 1) * 10000;
    wait_release();
    start_level(); tick_vbl = vbl_count; tick_acc = 0;
    for (;;) {
        read_input();
        if (keytab[1]) break;
        if (keytab[0x19]) { paused ^= 1; while (keytab[0x19]) ; }
        if (paused) tick_vbl = vbl_count;
        tm_vbl = last_vbl; TM(0);
        if (!paused) {
          short nt;   /* feste Spielzeit: je nach Bilddauer 1-3 Spielschritte, damit alles ueberall gleich schnell laeuft */
          for (;;) {   /* erst weiterrechnen, wenn mindestens ein Spielschritt faellig ist (kein Standbild) */
              u32 v = vbl_count;
              short d = (short)(v - tick_vbl);
              if (d > 15) d = 15;
              tick_acc += d * 16; tick_vbl = v;
              if (tick_acc >= TICK16) break;
              while (vbl_count == v) ;
          }
          nt = (short)(tick_acc / TICK16);
          if (nt > 5) nt = 5;
          tick_acc -= nt * TICK16;
          if (tick_acc > TICK16) tick_acc = TICK16;
          while (nt--) {
            frame++;
            update_player();
            update_objects();
            weather_update();
            if (horn_cool > 0) horn_cool--;
            if (crash_flick > 0) {   /* oberer/unterer Rand (und Anzeigenhintergrund) flackern */
                static const u16 fc[4] = { 0x700, 0x000, 0x760, 0x777 };
                u16 c = --crash_flick ? fc[(crash_flick >> 1) & 3] : 0;
                if (crash_flick) { raster_tab[0] = raster_tab[1] = raster_tab[25] = c; }
                else { raster_tab[0] = sky_tab[wx_sky][0]; raster_tab[1] = sky_tab[wx_sky][1]; raster_tab[25] = sky_tab[wx_sky][25]; }
            }
            PF(3, carrier_update());
            {   /* Cheat: dreimal L kurz hintereinander = 3 Extraleben */
                static short l_prev, l_cnt; static u32 l_last;
                short l_now = keytab[0x26] ? 1 : 0;
                if (l_now && !l_prev) {
                    if (frame - l_last > 25) l_cnt = 0;
                    l_last = frame;
                    if (++l_cnt == 3) {
                        l_cnt = 0; lives += 3; hud_dirty = 2;
                        show_msg("CHEAT: 3 EXTRALEBEN!", 100);
                        sfx_b(5, 60, 0x40);
                    }
                }
                l_prev = l_now;
            }
            if (score >= next_bonus) {   /* Bonusleben */
                next_bonus += 10000;
                lives++; hud_dirty = 2;
                show_msg("BONUSLEBEN!", 100);
                sfx_b(5, 60, 0x40);
            }
#ifdef TESTKEYS
            if (keytab[0x24]) { short q; spawn_air(); for (q = 0; q < MAXOBJ; q++) if (objs[q].type == O_JET || objs[q].type == O_HELI) objs[q].x -= 200; for (q = 0; q < MAXOBJ; q++) if (objs[q].type == O_JET || objs[q].type == O_HELI) kill_obj(&objs[q]); }
            if (keytab[0x23]) { short q; for (q = 0; q < MAXOBJ; q++) if (objs[q].type == O_CRUISER) objs[q].hp = 3; }
            if (keytab[0x1f]) smp_play(sonar_smp, SONAR_LEN, SONAR_TDDR);
            if (keytab[0x11]) smp_play(whale_smp, WHALE_LEN, WHALE_TDDR);
            if (keytab[0x2f]) horn_play();
            if (keytab[0x25]) { short q; for (q = 0; q < MAXOBJ; q++) if (objs[q].type == O_SHIP || objs[q].type == O_CRUISER) kill_obj(&objs[q]); }
#endif
            if (msg_timer > 0) msg_timer--;
          }
            TM(1);
            /* Gelaendestreifen nachladen */
            terrain_work(150);
        }
        TM(2);
        draw_frame(screens[backbuf]);
        TM(6);
        { short q; for (q = 1; q < 7; q++) { short d = tm[q] - tm[q - 1]; if (d > tmax[q]) tmax[q] = d; tsum[q] += d; } }
#ifdef TESTPERF
        if ((frame & PERFWIN) == 0) { short q; for (q = 0; q < 4; q++) { pf_show[q] = pf_max[q]; pf_max[q] = 0; } }
#endif
        if ((frame & PERFWIN) == 0) { short q; for (q = 1; q < 7; q++) { tshow[q] = tmax[q]; tavg[q] = (short)(tsum[q] >> 5); tmax[q] = 0; tsum[q] = 0; } }
        if (paused) { put_text(screens[backbuf], 17, 80, "PAUSE", 9, -1); mark_rows(80, 8); }
        if (keytab[0x3b]) { dbg_on ^= 1; while (keytab[0x3b]) ; }
#ifdef TESTPERF
        { short q; char b[5]; for (q = 1; q < 7; q++) { num_str(b, (u32)(tavg[q] > 999 ? 999 : tavg[q]), 3); put_text(screens[backbuf], (short)(q * 4), 24, b, 11, -1); }
          for (q = 0; q < 4; q++) { num_str(b, (u32)(pf_show[q] > 999 ? 999 : pf_show[q]), 3); put_text(screens[backbuf], (short)(4 + q * 4), 32, b, 12, -1); }
          mark_rows(32, 8);
          num_str(b, (u32)(dbg_show > 999 ? 999 : dbg_show), 3); put_text(screens[backbuf], 30, 24, b, 9, -1); mark_rows(24, 8); }
#endif
#ifdef TESTPOS
        { char b[6]; num_str(b, (u32)pwx, 4); put_text(screens[backbuf], 36, 30, b, 11, -1); num_str(b, (u32)(vbl_count % 10000), 4); put_text(screens[backbuf], 36, 38, b, 11, -1); num_str(b, (u32)(frame % 10000), 4); put_text(screens[backbuf], 36, 46, b, 11, -1); mark_rows(30, 24); }
#endif
        if (dbg_on) { char b[4]; num_str(b, (u32)dbg_show, 3); put_text(screens[backbuf], 37, 20, b, 11, -1); mark_rows(20, 8);
}
        flip();
        if (pstate == P_DONE && ptimer == 0) {
            level++;
            start_level(); tick_vbl = vbl_count; tick_acc = 0;
        }
        if (pstate == P_OVER && ptimer == 0) break;
    }
    snd_engine_vol = 0;
    thunder_t = 0;
    if (horn_on) { smp_stop(); horn_on = 0; }
    psg(8, 0); psg(9, 0);
    set_sky(0);
    set_pal(0);
    check_highscore();
}

static void run(void)
{
    short i;
    u8 *f;
    u8 *fh;
    screens[0] = (u8 *)(((u32)scrmem + 255) & ~255UL);
    screens[1] = screens[0] + 32000;
    for (i = 0; i < 16; i++) old_pal[i] = HW_PAL[i];
    old_rez = xb_getrez();
    if (old_rez == 2) return;   /* Monochrommonitor: nicht unterstuetzt */
    old_phys = xb_physbase();
    old_log = xb_logbase();
    /* Systemzeichensatz 8x8 kopieren */
    fh = (u8 *)linea_font8();
    {
        short first = *(short *)(fh + 36), last = *(short *)(fh + 38);
        short fw = *(short *)(fh + 80);
        u16 *off = *(u16 **)(fh + 72);
        u8 *dat = *(u8 **)(fh + 76);
        short c, r;
        for (c = first; c <= last && c < 256; c++)
            for (r = 0; r < 8; r++) font8[c][r] = dat[r * fw + (off[c - first] >> 3)];
    }
    {   /* eigene Zeichen: 1 Balken voll, 2 Balken leer, 3 Flugzeug */
        static const u8 g[3][8] = {
            {0x00, 0xfe, 0xfe, 0xfe, 0xfe, 0xfe, 0xfe, 0x00},
            {0x00, 0xfe, 0x82, 0x82, 0x82, 0x82, 0xfe, 0x00},
            {0x00, 0x40, 0x60, 0x7f, 0xfe, 0x18, 0x00, 0x00} };
        for (i = 0; i < 8; i++) { font8[1][i] = g[0][i]; font8[2][i] = g[1][i]; font8[3][i] = g[2][i]; }
    }
    f = 0; (void)f;
    hs_load();
    linea_hidemouse();
    fast_clear(screens[0], 64000L);
    xb_setscreen(screens[0], screens[0], 0);
    xb_vsync();
    *(volatile u8 *)0xffff8260 = 0;          /* niedrige Aufloesung erzwingen */
    *(volatile u16 *)0x44c = 0;               /* sshiftmd */
    set_screen_hw(screens[0]);
    for (i = 0; i < 16; i++) HW_PAL[i] = palette[i];
    setup_raster();
    terrain_init_tables();
    sound_init();
    hw_install();
    backbuf = 1;
    while (title()) game();
    sound_off();
    hw_restore();
    if (hs_changed) hs_save();
    xb_vsync();
    *(volatile u8 *)0xffff8260 = (u8)old_rez;
    *(volatile u16 *)0x44c = (u16)old_rez;
    xb_setscreen(old_log, old_phys, old_rez);
    xb_vsync();
    for (i = 0; i < 16; i++) HW_PAL[i] = old_pal[i];
    linea_showmouse();
}

int main(void)
{
    long ssp = gemdos_super(0);
    run();
    gemdos_super(ssp);
    return 0;
}
