#ifndef IVY_WINDOW_H
#define IVY_WINDOW_H

#include "ivy_types.h"

bool Ivy_Window_Init(struct AppState *state, int width, int height, const char *title);
void Ivy_Window_PollEvents(struct AppState *state);
void Ivy_Window_Cleanup(struct AppState *state);

#endif
