#pragma once
#include <SDL2/SDL.h>
void osd_text(SDL_Renderer *r, const char *s, float cx, float cy, float px);   /* centred, capitals; px = size of one font pixel */
int osd_letter(const char **s, int *mark);      /* the next letter of a UTF-8 text as a capital, and the mark over it (1 acute, 2 grave, 3 two dots, 4 double acute, 5 circumflex, 6 tilde, 7 ring) */
float osd_text_width(SDL_Renderer *r, const char *s, float px);   /* how wide osd_text draws it */
void osd_show(const char *s);           /* a short message over the picture for about two seconds */
extern int osd_fps;                     /* walker.ini fps=1, Ctrl+F11: frames per second in the corner */
extern float osd_right;                 /* pixels to leave free at the right of the FPS counter (a touch button is there) */
void osd_draw(SDL_Renderer *r);         /* once per frame, after the game picture */
