#pragma once
#include <SDL2/SDL.h>
enum { TA_NONE, TA_LEFT, TA_RIGHT, TA_FIRE, TA_TARGET, TA_CLOSE, TA_SLIDERS, TA_UP, TA_DOWN };
/* round: 1 = a circle / pill, less = rounded corners; tint: 0xRRGGBB. Window pixels, the logical size must be off. */
void touchart_button(SDL_Renderer *r, SDL_FRect b, float round, int icon, int held, Uint32 tint);
extern int touchart_alpha;               /* 0..255 for the buttons drawn from now on */
void touchart_reset(void);
