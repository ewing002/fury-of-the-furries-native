/* Text over the game picture, in window pixels: short messages (a filter was changed ...) and the labels of the touch buttons. */
#include "osd.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>

static const struct { char c; unsigned char rows[7]; } font[] = {
    { 'A', { 14, 17, 17, 31, 17, 17, 17 } }, { 'B', { 30, 17, 17, 30, 17, 17, 30 } }, { 'C', { 14, 17, 16, 16, 16, 17, 14 } },
    { 'D', { 30, 17, 17, 17, 17, 17, 30 } }, { 'E', { 31, 16, 16, 30, 16, 16, 31 } }, { 'F', { 31, 16, 16, 30, 16, 16, 16 } },
    { 'G', { 14, 17, 16, 23, 17, 17, 15 } }, { 'H', { 17, 17, 17, 31, 17, 17, 17 } }, { 'I', { 14, 4, 4, 4, 4, 4, 14 } },
    { 'J', { 7, 2, 2, 2, 2, 18, 12 } }, { 'K', { 17, 18, 20, 24, 20, 18, 17 } }, { 'L', { 16, 16, 16, 16, 16, 16, 31 } },
    { 'M', { 17, 27, 21, 21, 17, 17, 17 } }, { 'N', { 17, 17, 25, 21, 19, 17, 17 } }, { 'O', { 14, 17, 17, 17, 17, 17, 14 } },
    { 'P', { 30, 17, 17, 30, 16, 16, 16 } }, { 'Q', { 14, 17, 17, 17, 21, 18, 13 } }, { 'R', { 30, 17, 17, 30, 20, 18, 17 } },
    { 'S', { 15, 16, 16, 14, 1, 1, 30 } }, { 'T', { 31, 4, 4, 4, 4, 4, 4 } }, { 'U', { 17, 17, 17, 17, 17, 17, 14 } },
    { 'V', { 17, 17, 17, 17, 17, 10, 4 } }, { 'W', { 17, 17, 17, 21, 21, 21, 10 } }, { 'X', { 17, 17, 10, 4, 10, 17, 17 } },
    { 'Y', { 17, 17, 10, 4, 4, 4, 4 } }, { 'Z', { 31, 1, 2, 4, 8, 16, 31 } },
    { '0', { 14, 17, 19, 21, 25, 17, 14 } }, { '1', { 4, 12, 4, 4, 4, 4, 14 } }, { '2', { 14, 17, 1, 2, 4, 8, 31 } },
    { '3', { 31, 2, 4, 2, 1, 17, 14 } }, { '4', { 2, 6, 10, 18, 31, 2, 2 } }, { '5', { 31, 16, 30, 1, 1, 17, 14 } },
    { '6', { 6, 8, 16, 30, 17, 17, 14 } }, { '7', { 31, 1, 2, 4, 8, 8, 8 } }, { '8', { 14, 17, 17, 14, 17, 17, 14 } },
    { '9', { 14, 17, 17, 15, 1, 2, 12 } }, { '%', { 24, 25, 2, 4, 8, 19, 3 } }, { ':', { 0, 12, 12, 0, 12, 12, 0 } },
    { '-', { 0, 0, 0, 31, 0, 0, 0 } }, { '+', { 0, 4, 4, 31, 4, 4, 0 } }, { '.', { 0, 0, 0, 0, 0, 12, 12 } },
    { ',', { 0, 0, 0, 0, 12, 4, 8 } }, { '(', { 2, 4, 8, 8, 8, 4, 2 } }, { ')', { 8, 4, 2, 2, 2, 4, 8 } },
    { '/', { 0, 1, 2, 4, 8, 16, 0 } },
};

/* UTF-8 -> a capital of the font, with the mark over it: 1 acute, 2 grave, 3 two dots, 4 double acute, 5 circumflex, 6 tilde, 7 ring */
int osd_letter(const char **s, int *mark)
{
    static const char base[] = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYTS", marks[] = { 2, 1, 5, 6, 3, 7, 0, 0, 2, 1, 5, 3, 2, 1, 5, 3, 0, 6, 2, 1, 5, 6, 3, 0, 0, 2, 1, 5, 3, 1, 0, 0 };
    unsigned c = (unsigned char)*(*s)++;
    *mark = 0;
    if (c < 0x80) return toupper((int)c);
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
    c &= 0x3F >> more;
    while (more-- && (**s & 0xC0) == 0x80) c = c << 6 | (unsigned)(*(*s)++ & 0x3F);
    if (c == 0x150 || c == 0x151) { *mark = 4; return 'O'; }
    if (c == 0x170 || c == 0x171) { *mark = 4; return 'U'; }
    if (c == 0xDF) return 'S';
    if (c >= 0xE0 && c <= 0xFE) c -= 0x20;
    if (c >= 0xC0 && c < 0xE0) { *mark = marks[c - 0xC0]; return base[c - 0xC0]; }
    return ' ';
}
static int length(const char *s) { int n = 0, m; while (*s) { osd_letter(&s, &m); n++; } return n; }

/* The letters are made once per glyph at 8x the size: every lit font pixel adds a soft round blob, and what is above a threshold is the
 * letter. Corners come out round and diagonals smooth; the finished picture is drawn scaled with linear filtering. */
#include <math.h>
#include <stdlib.h>
#define GW 8                                     /* the cell: 8 font pixels wide (one before the glyph, two after) ... */
#define GH 12                                    /* ... and 12 high: 3 above the first row for the marks, 2 below */
#define GX0 1
#define GY0 3
static struct { SDL_Renderer *r; SDL_Texture *t; int ch, mark, ss; } cache[160];

static int lit(int ch, int mark, int col, int row2)           /* row2: half font pixels, so that the marks can sit between rows */
{
    static const unsigned char mark_rows[8][2] = { { 0, 0 }, { 2, 4 }, { 8, 4 }, { 0, 10 }, { 5, 10 }, { 4, 10 }, { 13, 22 }, { 4, 4 } };
    if (col < 0 || col > 4) return 0;
    if (row2 < 0)                                                /* -5 and -3 are the two rows of the mark (-2.5 and -1.5) */
        return (row2 == -5 || row2 == -3) && (mark_rows[mark][row2 == -5 ? 0 : 1] & (16 >> col));
    if (row2 & 1 || row2 >= 14) return 0;
    for (int g = 0; g < (int)(sizeof font / sizeof font[0]); g++)
        if (font[g].c == ch) return (font[g].rows[row2 / 2] & (16 >> col)) != 0;
    return 0;
}

static SDL_Texture *glyph(SDL_Renderer *r, int ch, int mark, int SS)      /* SS: samples per font pixel, twice the size it is drawn at: scaling down averages */
{
    int free_slot = -1;
    for (int i = 0; i < (int)(sizeof cache / sizeof cache[0]); i++) {
        if (cache[i].t && cache[i].r == r && cache[i].ch == ch && cache[i].mark == mark && cache[i].ss == SS) return cache[i].t;
        if (!cache[i].t && free_slot < 0) free_slot = i;
    }
    if (free_slot < 0) { for (int i = 0; i < (int)(sizeof cache / sizeof cache[0]); i++) { SDL_DestroyTexture(cache[i].t); cache[i].t = NULL; } free_slot = 0; }
    int w = GW * SS, h = GH * SS;
    int made = 0; (void)made;
    Uint32 *px = malloc(4u * w * h);
    if (!px) return NULL;
    /* the blobs: centre of every lit pixel (the marks sit half a pixel off the grid) */
    float cx[80], cy[80];
    int n = 0;
    for (int row2 = -5; row2 < 14; row2++)
        for (int col = 0; col < 5; col++)
            if (lit(ch, mark, col, row2) && n < 80) { cx[n] = col + 0.5f; cy[n] = (row2 < 0 ? row2 / 2.0f : row2 / 2.0f) + 0.5f; n++; }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float fx = (x + 0.5f) / SS - GX0, fy = (y + 0.5f) / SS - GY0, v = 0;
            for (int i = 0; i < n; i++) {
                float dx = fx - cx[i], dy = fy - cy[i];
                if (dx > -1.6f && dx < 1.6f && dy > -1.6f && dy < 1.6f) v += expf(-(dx * dx + dy * dy) / (2 * 0.40f * 0.40f));
            }
            float a = (v - 0.42f) / 0.16f;
            a = a < 0 ? 0 : a > 1 ? 1 : a * a * (3 - 2 * a);
            px[y * w + x] = (Uint32)(a * 255) << 24 | 0x00FFFFFFu;
        }
    SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (t) { SDL_UpdateTexture(t, NULL, px, w * 4); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear); }
    free(px);
    cache[free_slot].r = r; cache[free_slot].t = t; cache[free_slot].ch = ch; cache[free_slot].mark = mark; cache[free_slot].ss = SS;
    return t;
}

/* ---- the system's own typeface (Segoe UI on Windows, Roboto on Android): the text is drawn into a bitmap by the system, kept as a texture
 * and shown 1:1. Where there is no such thing (or it fails) the pixel letters above are used. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static Uint8 *ttf_bitmap(const char *utf8, int size, int *w, int *h)
{
    wchar_t ws[200];
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, ws, 200) - 1;
    if (n <= 0) return NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HFONT f = CreateFontW(-size, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI"), old = SelectObject(dc, f);
    SIZE e;
    GetTextExtentPoint32W(dc, ws, n, &e);
    int bw = e.cx + 4, bh = e.cy + 4;
    BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), bw, -bh, 1, 32, BI_RGB } };
    Uint32 *bits = NULL;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0), ob = SelectObject(dc, bm);
    Uint8 *a = NULL;
    if (bits) {
        memset(bits, 0, 4u * bw * bh);
        SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT);
        TextOutW(dc, 2, 2, ws, n);
        GdiFlush();
        if ((a = malloc((size_t)bw * bh)))
            for (int i = 0; i < bw * bh; i++) { Uint32 p = bits[i]; Uint8 r = p >> 16, g = p >> 8, b = (Uint8)p; a[i] = r > g ? (r > b ? r : b) : (g > b ? g : b); }
        *w = bw; *h = bh;
    }
    SelectObject(dc, ob); SelectObject(dc, old);
    DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
    return a;
}
#elif defined(__ANDROID__)
int android_render_text(const char *utf8, int size, int *w, int *h, Uint8 **alpha);
static Uint8 *ttf_bitmap(const char *utf8, int size, int *w, int *h)
{
    Uint8 *a = NULL;
    return android_render_text(utf8, size, w, h, &a) ? a : NULL;
}
#else
static Uint8 *ttf_bitmap(const char *utf8, int size, int *w, int *h) { (void)utf8; (void)size; (void)w; (void)h; return NULL; }
#endif

static struct { SDL_Renderer *r; SDL_Texture *t; char text[100]; int size, w, h; Uint32 used; } tcache[48];
static int ttf_dead;                                         /* it failed once: do not try again */
static int ttf_get(SDL_Renderer *r, const char *s, float px)
{
    int size = (int)(px * 9.5f + 0.5f), oldest = 0;
    if (ttf_dead || !*s || strlen(s) > 90) return -1;
    for (int i = 0; i < 48; i++) {
        if (tcache[i].t && tcache[i].r == r && tcache[i].size == size && !strcmp(tcache[i].text, s)) { tcache[i].used = SDL_GetTicks(); return i; }
        if (!tcache[i].t) oldest = i;
        else if (tcache[oldest].t && tcache[i].used < tcache[oldest].used) oldest = i;
    }
    int w = 0, h = 0;
    Uint8 *a = ttf_bitmap(s, size, &w, &h);
    if (!a) { ttf_dead = 1; return -1; }
    Uint32 *px32 = malloc(4u * w * h);
    SDL_Texture *t = NULL;
    if (px32) {
        for (int i = 0; i < w * h; i++) px32[i] = (Uint32)a[i] << 24 | 0x00FFFFFFu;
        t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
        if (t) { SDL_UpdateTexture(t, NULL, px32, w * 4); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear); }
    }
    free(px32); free(a);
    if (!t) return -1;
    if (tcache[oldest].t) SDL_DestroyTexture(tcache[oldest].t);
    tcache[oldest].r = r; tcache[oldest].t = t; tcache[oldest].size = size; tcache[oldest].w = w; tcache[oldest].h = h; tcache[oldest].used = SDL_GetTicks();
    snprintf(tcache[oldest].text, sizeof tcache[oldest].text, "%s", s);
    return oldest;
}

float osd_text_width(SDL_Renderer *r, const char *s, float px)
{
    int i = ttf_get(r, s, px);
    return i >= 0 ? (float)tcache[i].w - 4 : ((float)length(s) * 6 - 1) * px;
}

void osd_text(SDL_Renderer *r, const char *s, float cx, float cy, float px)
{
    int i = ttf_get(r, s, px);
    if (i >= 0) {
        Uint8 tr, tg, tb, ta;
        SDL_GetRenderDrawColor(r, &tr, &tg, &tb, &ta);
        SDL_SetTextureColorMod(tcache[i].t, tr, tg, tb);
        SDL_SetTextureAlphaMod(tcache[i].t, ta);
        SDL_FRect d = { (float)(int)(cx - tcache[i].w / 2.0f + 0.5f), (float)(int)(cy - tcache[i].h / 2.0f + 0.5f), (float)tcache[i].w, (float)tcache[i].h };
        SDL_RenderCopyF(r, tcache[i].t, NULL, &d);
        return;
    }
    Uint8 cr, cg, cb, ca;
    SDL_GetRenderDrawColor(r, &cr, &cg, &cb, &ca);
    float x0 = cx - ((float)length(s) * 6 - 1) * px / 2, y0 = cy - 3.5f * px;
    int ss = (int)(px * 2 + 0.5f);
    ss = ss < 4 ? 4 : ss > 24 ? 24 : ss;
    for (int n = 0, mark; *s; n++) {
        int ch = osd_letter(&s, &mark);
        if (ch == ' ') continue;
        SDL_Texture *t = glyph(r, ch, mark, ss);
        if (!t) continue;
        SDL_SetTextureColorMod(t, cr, cg, cb);
        SDL_SetTextureAlphaMod(t, ca);
        SDL_FRect d = { x0 + (n * 6 - GX0) * px, y0 - GY0 * px, GW * px, GH * px };
        SDL_RenderCopyF(r, t, NULL, &d);
    }
}

static char msg[96];
static Uint32 until;
int osd_fps;
float osd_right;
static char fps_text[24];
static void count_fps(void)
{
    static Uint64 from;
    static int n;
    Uint64 now = SDL_GetPerformanceCounter(), f = SDL_GetPerformanceFrequency();
    if (!from || now - from > 3 * f) { from = now; n = 0; return; }
    n++;
    if (now - from >= f / 2) { snprintf(fps_text, sizeof fps_text, "%.0f FPS", (double)n * f / (double)(now - from)); from = now; n = 0; }
}
void osd_show(const char *s) { snprintf(msg, sizeof msg, "%s", s); until = SDL_GetTicks() + 1800; }

void osd_draw(SDL_Renderer *r)
{
    Uint32 now = SDL_GetTicks();
    if (osd_fps) count_fps();
    if (msg[0] && (Sint32)(until - now) <= 0) msg[0] = 0;
    if (!msg[0] && !(osd_fps && fps_text[0])) return;
    int lw, lh, w, h, a = (int)(until - now) < 300 ? (int)(until - now) * 255 / 300 : 255;
    SDL_bool whole = SDL_RenderGetIntegerScale(r);
    SDL_RenderGetLogicalSize(r, &lw, &lh);
    SDL_RenderSetLogicalSize(r, 0, 0);
    SDL_GetRendererOutputSize(r, &w, &h);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    float px = (float)(h / 240 > 1 ? h / 240 : 1);
    if (osd_fps && fps_text[0]) {
        float fw = osd_text_width(r, fps_text, px), fx = w - fw - 6 * px - osd_right;
        SDL_FRect fb = { fx - 3 * px, 4 * px, fw + 5 * px, 13 * px };
        SDL_SetRenderDrawColor(r, 0, 0, 0, 150); SDL_RenderFillRectF(r, &fb);
        SDL_SetRenderDrawColor(r, 120, 255, 120, 255);
        osd_text(r, fps_text, fx + fw / 2, 10.5f * px, px);
    }
    if (msg[0]) {
    float tw = osd_text_width(r, msg, px) + 8 * px;
    SDL_FRect box = { (w - tw) / 2, h * 0.07f - 7 * px, tw, 14 * px };
    SDL_SetRenderDrawColor(r, 0, 0, 0, (Uint8)(a * 170 / 255)); SDL_RenderFillRectF(r, &box);
    SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)a);
    osd_text(r, msg, w / 2.0f, box.y + 7 * px, px);
    }
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    SDL_RenderSetLogicalSize(r, lw, lh);
    SDL_RenderSetIntegerScale(r, whole);
}
