#pragma once
#include <stdint.h>
/* enlarges w x h pixels (stride in pixels) to 4w x 4h (pitch in bytes) */
void bicubic4(const uint32_t *src, int stride, int w, int h, void *dst, int pitch);
