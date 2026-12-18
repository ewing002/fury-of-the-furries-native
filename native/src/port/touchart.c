/* The look of the on-screen controls, shared by the ports: glassy buttons with smooth edges and an icon, drawn once into
 * textures from distance functions (no picture files), one for the button at rest and one for it held down. */
#include "touchart.h"
#include <math.h>
#include <stdlib.h>

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float seg(float x, float y, float x0, float y0, float x1, float y1)         /* distance to a line segment */
{
    float dx = x1 - x0, dy = y1 - y0, t = clamp01(((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy));
    return hypotf(x - x0 - t * dx, y - y0 - t * dy);
}
/* distance to the icon's lines / area, in units of the button's smaller half size, centre 0,0 */
static float icon_distance(int icon, float x, float y)
{
    float r = hypotf(x, y), d = 9;
    switch (icon) {
    case TA_UP: { float t = x; x = -y; y = t; return icon_distance(TA_RIGHT, x, y); }      /* the arrow turned up / down */
    case TA_DOWN: { float t = x; x = y; y = -t; return icon_distance(TA_RIGHT, x, y); }
    case TA_LEFT: x = -x;                                       /* fall through: the same arrow, mirrored */
    case TA_RIGHT: return fminf(seg(x, y, -0.16f, -0.36f, 0.22f, 0), seg(x, y, 0.22f, 0, -0.16f, 0.36f)) - 0.085f;
    case TA_TARGET:                                             /* lock-on: a ring with four ticks and a dot */
        d = fabsf(r - 0.34f) - 0.045f;
        d = fminf(d, fminf(seg(x, y, 0, -0.56f, 0, -0.24f), seg(x, y, 0, 0.24f, 0, 0.56f)) - 0.045f);
        d = fminf(d, fminf(seg(x, y, -0.56f, 0, -0.24f, 0), seg(x, y, 0.24f, 0, 0.56f, 0)) - 0.045f);
        return fminf(d, r - 0.07f);
    case TA_FIRE: {                                             /* a burst: eight rays of two lengths */
        float a = atan2f(y, x), p = cosf(a * 8) * 0.5f + 0.5f, big = cosf(a * 4) > 0 ? 1.0f : 0.72f;
        return (r - (0.20f + 0.32f * big * powf(p, 1.6f))) * 0.62f;
    }
    case TA_SLIDERS:                                            /* settings: three lines, each with a knob */
        for (int k = -1; k <= 1; k++) {
            float ly = k * 0.27f, kx = k == 0 ? 0.16f : -0.14f;
            d = fminf(d, fminf(seg(x, y, -0.38f, ly, 0.38f, ly) - 0.035f, hypotf(x - kx, y - ly) - 0.10f));
        }
        return d;
    case TA_CLOSE: return fminf(seg(x, y, -0.30f, -0.30f, 0.30f, 0.30f), seg(x, y, 0.30f, -0.30f, -0.30f, 0.30f)) - 0.07f;
    }
    return d;
}

typedef struct { SDL_Texture *t; SDL_Renderer *r; int w, h, icon, held; float round; Uint32 tint; } art;
static art cache[24];
int touchart_alpha = 255;
void touchart_reset(void) { for (int i = 0; i < 24; i++) { if (cache[i].t) SDL_DestroyTexture(cache[i].t); cache[i].t = NULL; } }

static SDL_Texture *make(SDL_Renderer *ren, int w, int h, float round, int icon, int held, Uint32 tint)
{
    Uint32 *px = malloc(4u * w * h);
    if (!px) return NULL;
    float tr = (float)(tint >> 16 & 255), tg = (float)(tint >> 8 & 255), tb = (float)(tint & 255), m = (w < h ? w : h) / 2.0f, rr = round * m;
    float rim = fmaxf(1.5f, m * 0.035f);
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            float x = i + 0.5f - w / 2.0f, y = j + 0.5f - h / 2.0f, qx = fabsf(x) - (w / 2.0f - 1 - rr), qy = fabsf(y) - (h / 2.0f - 1 - rr);
            float d = hypotf(fmaxf(qx, 0), fmaxf(qy, 0)) + fminf(fmaxf(qx, qy), 0) - rr;      /* distance to the edge, negative inside */
            float in = clamp01(0.5f - d), up = 0.5f - y / h;                                  /* 1 at the top, 0 at the bottom */
            /* glass: dark and clear, lighter towards the top, the tint gathering at the edge; held: filled with the tint */
            float edge = clamp01(1 + d / (m * 0.55f)), a = held ? 0.62f : 0.30f + 0.10f * edge;
            float k = held ? 0.80f + 0.20f * up : 0.10f + 0.16f * up + 0.22f * edge * edge;
            float r = tr * k, g = tg * k, b = tb * k;
            float line = clamp01(0.5f - (fabsf(d + rim) - rim / 2));                          /* the bright rim */
            float la = (held ? 0.95f : 0.50f + 0.30f * up) * line;
            r += (tr * 0.5f + 128 - r) * la; g += (tg * 0.5f + 128 - g) * la; b += (tb * 0.5f + 128 - b) * la; a += (0.9f - a) * la;
            if (icon) {
                float u = m, s = clamp01(0.5f - icon_distance(icon, x / u, (y - m * 0.03f) / u) * u), c = clamp01(0.5f - icon_distance(icon, x / u, y / u) * u);
                a += (0.45f - a) * s * 0.5f; r *= 1 - s * 0.7f; g *= 1 - s * 0.7f; b *= 1 - s * 0.7f;      /* a soft shadow */
                r += (255 - r) * c; g += (255 - g) * c; b += (255 - b) * c; a += (0.95f - a) * c;
            }
            a *= in;
            px[j * w + i] = (Uint32)(a * 255) << 24 | (Uint32)fminf(r, 255) << 16 | (Uint32)fminf(g, 255) << 8 | (Uint32)fminf(b, 255);
        }
    SDL_Texture *t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (t) { SDL_UpdateTexture(t, NULL, px, w * 4); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); }
    free(px);
    return t;
}

void touchart_button(SDL_Renderer *r, SDL_FRect b, float round, int icon, int held, Uint32 tint)
{
    int w = (int)(b.w + 0.5f), h = (int)(b.h + 0.5f), slot = -1;
    if (w < 4 || h < 4) return;
    for (int i = 0; i < 24; i++) {
        art *a = &cache[i];
        if (a->t && a->r == r && a->w == w && a->h == h && a->icon == icon && a->held == held && a->round == round && a->tint == tint) { SDL_SetTextureAlphaMod(a->t, (Uint8)touchart_alpha); SDL_RenderCopyF(r, a->t, NULL, &b); return; }
        if (!a->t && slot < 0) slot = i;
    }
    if (slot < 0) { touchart_reset(); slot = 0; }               /* the window changed its size several times */
    cache[slot] = (art){ make(r, w, h, round, icon, held, tint), r, w, h, icon, held, round, tint };
    if (cache[slot].t) SDL_SetTextureAlphaMod(cache[slot].t, (Uint8)touchart_alpha);
    if (cache[slot].t) SDL_RenderCopyF(r, cache[slot].t, NULL, &b);
}
