#ifndef IVY_EGL_H
#define IVY_EGL_H

#include "ivy/fwd.h"
#include "ivy/types.h"

#include <EGL/egl.h>

#ifdef __cplusplus
extern "C" {
#endif

struct IvyEGL {
    EGLDisplay display;
    EGLConfig config;
    EGLContext context;
    u32 vao, vbo;
};

void Ivy_EGL_Init(IvyWaylandCore *core);

#ifdef __cplusplus
}
#endif

#endif