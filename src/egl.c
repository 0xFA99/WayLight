#include "ivy/egl.h"
#include "ivy/wayland/core.h"

static const int attributes[] = {
    EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
    EGL_SURFACE_TYPE,    EGL_WINDOW_BIT,
    EGL_RED_SIZE,   8, EGL_GREEN_SIZE, 8,
    EGL_BLUE_SIZE,  8, EGL_ALPHA_SIZE, 8,
    EGL_NONE
};

static const int contextAttributes[] = {
    EGL_CONTEXT_CLIENT_VERSION, 3,
    EGL_NONE
};

void Ivy_EGL_Init(IvyWaylandCore *core)
{
    IVY_ASSERT(core != NULL, "[WARNING] IvyWaylandCore is NULL!");

    core->egl.display = eglGetDisplay(core->display);
    IVY_CHECK(core->egl.display != EGL_NO_DISPLAY, "[WARNING] EGL Failed to get display!");

    int numConfigs;
    bool status = eglInitialize(core->egl.display, NULL, NULL);
    IVY_CHECK(status != false, "[WARNING] EGL Failed to initialize!");

    eglBindAPI(EGL_OPENGL_ES_API);
    eglChooseConfig(core->egl.display, attributes, &core->egl.config, 1, &numConfigs);

    core->egl.context = eglCreateContext(core->egl.display, core->egl.config, EGL_NO_CONTEXT, contextAttributes);
    IVY_CHECK(core->egl.context != EGL_NO_CONTEXT, "[WARNING] EGL Failed to create context!");

    int pBufferAttribs[] = { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };
    EGLSurface tempSurface = eglCreatePbufferSurface(core->egl.display, core->egl.config, pBufferAttribs);
    IVY_CHECK(tempSurface != EGL_NO_SURFACE, "[WARNING] EGL Failed to create temporary surface!");

    status = eglMakeCurrent(core->egl.display, tempSurface, tempSurface, core->egl.context);
    IVY_CHECK(status != false, "[WARNING] Failed to make temporary surface context current!");
}
