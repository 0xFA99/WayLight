#ifndef IVY_TYPES_H
#define IVY_TYPES_H

#include <stdbool.h>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include <wayland-cursor.h>
#include <wayland-egl-core.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include "xdg-shell-client-protocol.h"

struct IvyVertex {
    float x, y;
    float r, g, b, a;
    float u, v;
};

struct AppState {
    struct wl_display       *display;
    struct wl_registry      *registry;
    struct wl_compositor    *compositor;
    struct wl_surface       *surface;
    struct wl_egl_window    *egl_window;

    struct xdg_surface      *xdg_surface;
    struct xdg_toplevel     *xdg_toplevel;
    struct xdg_wm_base      *xdg_wm_base;

    struct wl_seat          *seat;
    struct wl_pointer       *pointer;
    struct wl_shm           *shm;
    struct wl_cursor_theme  *cursor_theme;
    struct wl_surface       *cursor_surface;
    uint32_t                 pointer_serial;

    double                   mouse_x;
    double                   mouse_y;
    bool                     mouse_pressed;

    EGLDisplay              egl_display;
    EGLConfig               egl_config;
    EGLContext              egl_context;
    EGLSurface              egl_surface;

    GLuint                  vao;
    GLuint                  vbo;

    int width, height;

    bool running;
};

#endif
