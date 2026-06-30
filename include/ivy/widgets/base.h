#ifndef IVY_WIDGETS_BASE_H
#define IVY_WIDGETS_BASE_H

#include "ivy/wayland/listener.h"
#include "wlr-layer-shell-unstable-v1-client-protocol.h"

#include <EGL/egl.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    struct wl_callback_listener             callback;
    struct zwlr_layer_surface_v1_listener   surface;
} IvyWidgetListener;

struct IvyWidgetBase {
    struct wl_surface               *surface;
    struct zwlr_layer_surface_v1    *layer_surface;
    struct wl_egl_window            *egl_window;
    EGLSurface                       egl_surface;
    int                              width, height;

    IvyWidgetListener                listener;

    const char                      *namespace;
    bool                             configured;
};

#ifdef __cplusplus
}
#endif

#endif