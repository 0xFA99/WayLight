#ifndef IVY_RENDERER_H
#define IVY_RENDERER_H

#include "ivy_types.h"

bool Ivy_Renderer_Init(struct AppState *state);

void Ivy_DrawRectangle(struct AppState *state,
                        float x, float y, float width, float height,
                        float radius, float r, float g, float b, float a);

void Ivy_Frame_Render(struct AppState *state);

void Ivy_Renderer_Cleanup(struct AppState *state);

#endif
