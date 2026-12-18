/* Bicubic (Catmull-Rom) enlargement of the game picture by 4 in both directions, on the CPU: the SDL renderer has no shaders.
 * The renderer scales the result the rest of the way to the window bilinearly, which at this size is hardly visible. */
#include <stdint.h>
#include <string.h>
#include "bicubic.h"

#define MAXW 400
typedef int16_t px4 __attribute__((vector_size(8)));            /* one pixel, 4 channels (GCC / clang vectors: SSE2, NEON) */
typedef int16_t v8 __attribute__((vector_size(16)));
typedef uint8_t b8 __attribute__((vector_size(8)));
static px4 lines[4][MAXW * 4] __attribute__((aligned(16)));     /* four source rows, already enlarged sideways */
static const int16_t wt[4][4] = {               /* Catmull-Rom weights * 64 at 1/8, 3/8, 5/8, 7/8 between pixels 1 and 2 (fits 16 bits) */
    { -3, 62, 6, -1 }, { -5, 47, 25, -3 }, { -3, 25, 47, -5 }, { -1, 6, 62, -3 } };

static void widen(const uint32_t *src, int w, px4 *out)
{
    static px4 in[MAXW + 4];                    /* source pixels -2 .. w + 1, the edge ones repeated */
    for (int x = -2; x < w + 2; x++) {
        uint32_t v = src[x < 0 ? 0 : x >= w ? w - 1 : x];
        in[x + 2] = (px4){ (int16_t)(v & 255), (int16_t)(v >> 8 & 255), (int16_t)(v >> 16 & 255), (int16_t)(v >> 24) };
    }
    /* output pixels 4x-2 .. 4x+1 lie between source pixels x-1 and x, at 1/8 .. 7/8 */
    for (int x = 0; x <= w; x++) {
        const px4 *p = in + x;                  /* source pixels x-2 .. x+1 */
        for (int f = 0; f < 4; f++) {
            int o = x * 4 - 2 + f;
            if (o >= 0 && o < w * 4) out[o] = (p[0] * wt[f][0] + p[1] * wt[f][1] + p[2] * wt[f][2] + p[3] * wt[f][3] + 32) >> 6;
        }
    }
}

static void blend_rows(const v8 *a, const v8 *b, const v8 *c, const v8 *d, const int16_t *w, uint8_t *out, int n)
{
    const v8 top = { 255, 255, 255, 255, 255, 255, 255, 255 };
    for (int i = 0; i < n; i++) {
        v8 v = (a[i] * w[0] + b[i] * w[1] + c[i] * w[2] + d[i] * w[3] + 32) >> 6;
        v &= v > 0;                             /* below 0 -> 0 */
        v8 over = v > top;
        v = (v & ~over) | (top & over);
        b8 q = __builtin_convertvector(v, b8);
        memcpy(out + i * 8, &q, 8);
    }
}

void bicubic4(const uint32_t *src, int stride, int w, int h, void *dst, int pitch)
{
    int have[4] = { -1, -1, -1, -1 };
    if (w > MAXW) w = MAXW;
    for (int y = 0; y < h * 4; y++) {
        int p = (y * 2 + 1 - 4 + 8) / 8 - 1, f = ((y * 2 + 1 - 4 + 8) % 8) / 2;
        const v8 *l[4];
        for (int k = 0; k < 4; k++) {
            int q = p - 1 + k;
            q = q < 0 ? 0 : q >= h ? h - 1 : q;
            if (have[q & 3] != q) { widen(src + q * stride, w, lines[q & 3]); have[q & 3] = q; }
            l[k] = (const v8 *)lines[q & 3];
        }
        blend_rows(l[0], l[1], l[2], l[3], wt[f], (uint8_t *)dst + y * pitch, w * 2);
    }
}
