#ifndef SURFACE_H
#define SURFACE_H

#include "src/cue.h"
int init_surface(state *state);

void destroy_surface(state *state);
int ensure_surface(state *state, int w, int h);

#endif
