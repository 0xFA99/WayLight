#include "ivy_window.h"
#include "ivy_renderer.h"
#include <stdio.h>
#include <string.h>

static const struct wl_registry_listener Ivy_Registry_Listener;
static const struct xdg_wm_base_listener Ivy_XdgWmBase_Listener;
static const struct xdg_toplevel_listener Ivy_TopLevel_Listener;
static const struct xdg_surface_listener Ivy_Surface_Listener;
static const struct wl_callback_listener Ivy_Frame_Listener;

void Ivy_Window_SetCursor(struct AppState *state, const char *cursor_name)
{
    if (!state->pointer || !state->cursor_theme || !state->cursor_surface) return;

    struct wl_cursor *cursor = wl_cursor_theme_get_cursor(state->cursor_theme, cursor_name);
    if (!cursor) {
        if (strcmp(cursor_name, "pointer") == 0) {
            cursor = wl_cursor_theme_get_cursor(state->cursor_theme, "hand2");
        }
    }

    if (cursor && cursor->image_count > 0) {
        struct wl_cursor_image *image = cursor->images[0];
        struct wl_buffer *buffer = wl_cursor_image_get_buffer(image);

        if (buffer) {
            wl_pointer_set_cursor(state->pointer, state->pointer_serial,
                                  state->cursor_surface,
                                  image->hotspot_x, image->hotspot_y);
            wl_surface_attach(state->cursor_surface, buffer, 0, 0);
            wl_surface_damage(state->cursor_surface, 0, 0, image->width, image->height);
            wl_surface_commit(state->cursor_surface);
        }
    }
}

static void Ivy_Pointer_HandleEnter(void *data, struct wl_pointer *pointer, uint32_t serial, struct wl_surface *surface, wl_fixed_t surface_x, wl_fixed_t surface_y)
{
    struct AppState *state = data;

    state->mouse_x = wl_fixed_to_double(surface_x);
    state->mouse_y = wl_fixed_to_double(surface_y);

    Ivy_Window_SetCursor(state, "left_ptr");
}

static void Ivy_Pointer_HandleLeave(void *data, struct wl_pointer *pointer, uint32_t serial, struct wl_surface *surface)
{
    struct AppState *state = data;

    state->mouse_x = -1.0;
    state->mouse_y = -1.0;
}

static void Ivy_Pointer_HandleMotion(void *data, struct wl_pointer *pointer, uint32_t time, wl_fixed_t surface_x, wl_fixed_t surface_y)
{
    struct AppState *state = data;

    state->mouse_x = wl_fixed_to_double(surface_x);
    state->mouse_y = wl_fixed_to_double(surface_y);

    if (state->mouse_x >= 400 && state->mouse_x <= 550 && state->mouse_y >= 70 && state->mouse_y <= 210)
        Ivy_Window_SetCursor(state, "pointer");

    else
        Ivy_Window_SetCursor(state, "left_ptr"); // Balikin ke panah biasa

}

static void Ivy_Pointer_HandleButton(void *data, struct wl_pointer *pointer, uint32_t serial, uint32_t time, uint32_t button, uint32_t button_state)
{
    struct AppState *state = data;
    // BTN_LEFT 272 (0x110)
    if (button == 272) {
        if (button_state == WL_POINTER_BUTTON_STATE_PRESSED) {
            state->mouse_pressed = true;

            if (state->mouse_x >= 400 && state->mouse_x <= 550 && state->mouse_y >= 70 && state->mouse_y <= 210) {
                printf("Clicked Coords: (%.1f, %.1f)\n", state->mouse_x, state->mouse_y);
            }

        }
        else {
            state->mouse_pressed = false;

            if (state->mouse_x >= 400 && state->mouse_x <= 550 && state->mouse_y >= 70 && state->mouse_y <= 210) {
                Ivy_Window_SetCursor(state, "pointer");
            }
        }
    }
}

static void Ivy_Pointer_HandleAxis(void *data, struct wl_pointer *pointer, uint32_t time, uint32_t axis, wl_fixed_t value) {}
static void Ivy_Pointer_HandleFrame(void *data, struct wl_pointer *pointer) {}
static void Ivy_Pointer_HandleAxisSource(void *data, struct wl_pointer *pointer, uint32_t axis_source) {}
static void Ivy_Pointer_HandleAxisStop(void *data, struct wl_pointer *pointer, uint32_t time, uint32_t axis) {}
static void Ivy_Pointer_HandleAxisDiscrete(void *data, struct wl_pointer *pointer, uint32_t axis, int32_t discrete) {}

static const struct wl_pointer_listener Ivy_Pointer_Listener = {
    .enter = Ivy_Pointer_HandleEnter,
    .leave = Ivy_Pointer_HandleLeave,
    .motion = Ivy_Pointer_HandleMotion,
    .button = Ivy_Pointer_HandleButton,
    .axis = Ivy_Pointer_HandleAxis,
    .frame = Ivy_Pointer_HandleFrame,
    .axis_source = Ivy_Pointer_HandleAxisSource,
    .axis_stop = Ivy_Pointer_HandleAxisStop,
    .axis_discrete = Ivy_Pointer_HandleAxisDiscrete,
};

// --- Seat Listener Handlers ---
static void Ivy_Seat_HandleCapabilities(void *data, struct wl_seat *seat, uint32_t capabilities) {
    struct AppState *state = data;
    if ((capabilities & WL_SEAT_CAPABILITY_POINTER) && !state->pointer) {
        state->pointer = wl_seat_get_pointer(state->seat);
        wl_pointer_add_listener(state->pointer, &Ivy_Pointer_Listener, state);
    } else if (!(capabilities & WL_SEAT_CAPABILITY_POINTER) && state->pointer) {
        wl_pointer_destroy(state->pointer);
        state->pointer = NULL;
    }
}

static void Ivy_Seat_HandleName(void *data, struct wl_seat *seat, const char *name) {}

static const struct wl_seat_listener Ivy_Seat_Listener = {
    .capabilities = Ivy_Seat_HandleCapabilities,
    .name = Ivy_Seat_HandleName,
};

static void Ivy_Registry_HandleGlobal(void *data, struct wl_registry *registry, uint32_t id, const char *interface, uint32_t version)
{
    struct AppState *state = data;

    if (strcmp(interface, wl_compositor_interface.name) == 0)
        state->compositor = wl_registry_bind(registry, id, &wl_compositor_interface, 4);

    else if (strcmp(interface, xdg_wm_base_interface.name) == 0)
        state->xdg_wm_base = wl_registry_bind(registry, id, &xdg_wm_base_interface, 1);

    else if (strcmp(interface, wl_shm_interface.name) == 0)
        state->shm = wl_registry_bind(registry, id, &wl_shm_interface, 1);

    else if (strcmp(interface, wl_seat_interface.name) == 0) {
        state->seat = wl_registry_bind(registry, id, &wl_seat_interface, 7);
        wl_seat_add_listener(state->seat, &Ivy_Seat_Listener, state);
    }
}

static void Ivy_Registry_HandleGlobalRemove(void *data, struct wl_registry *registry, uint32_t id) {}

static const struct wl_registry_listener Ivy_Registry_Listener = {
    .global = Ivy_Registry_HandleGlobal,
    .global_remove = Ivy_Registry_HandleGlobalRemove
};

// --- Xdg Wm Base Listener Implementation ---
static void Ivy_XdgWmBase_HandlePing(void *data, struct xdg_wm_base *xdg_wm_base, uint32_t serial)
{
    xdg_wm_base_pong(xdg_wm_base, serial);
}

static const struct xdg_wm_base_listener Ivy_XdgWmBase_Listener = {
    .ping = Ivy_XdgWmBase_HandlePing
};

// --- Top Level Listener Implementation ---
static void Ivy_TopLevel_HandleConfigure(void *data, struct xdg_toplevel *xdg_toplevel,
                                        int32_t width, int32_t height, struct wl_array *states)
{
    struct AppState *state = data;
    if (width > 0 && height > 0 && (width != state->width || height != state->height))
    {
        state->width = width;
        state->height = height;

        if (state->egl_window) {
            wl_egl_window_resize(state->egl_window, width, height, 0, 0);
            glViewport(0, 0, width, height);
        }

        // Update opaque region
        struct wl_region *region = wl_compositor_create_region(state->compositor);
        wl_region_add(region, 0, 0, width, height);
        wl_surface_set_opaque_region(state->surface, region);
        wl_region_destroy(region);
    }
}

static void Ivy_TopLevel_HandleClose(void *data, struct xdg_toplevel *xdg_toplevel)
{
    struct AppState *state = data;
    state->running = false;
}

static const struct xdg_toplevel_listener Ivy_TopLevel_Listener = {
    .configure = Ivy_TopLevel_HandleConfigure,
    .close = Ivy_TopLevel_HandleClose
};

// --- Surface Listener Implementation ---
static void Ivy_Surface_HandleConfigure(void *data, struct xdg_surface *xdg_surface, uint32_t serial)
{
    struct AppState *state = data;
    xdg_surface_ack_configure(xdg_surface, serial);

    Ivy_Frame_Render(state);

    struct wl_callback *callback = wl_surface_frame(state->surface);
    wl_callback_add_listener(callback, &Ivy_Frame_Listener, state);
}

static const struct xdg_surface_listener Ivy_Surface_Listener = {
    .configure = Ivy_Surface_HandleConfigure
};

// --- Frame Listener Implementation ---
static void Ivy_Frame_HandleFrameDone(void *data, struct wl_callback *callback, uint32_t callback_data)
{
    struct AppState *state = data;
    wl_callback_destroy(callback);

    Ivy_Frame_Render(state);

    struct wl_callback *next_callback = wl_surface_frame(state->surface);
    wl_callback_add_listener(next_callback, &Ivy_Frame_Listener, state);
}

static const struct wl_callback_listener Ivy_Frame_Listener = {
    .done = Ivy_Frame_HandleFrameDone
};

// --- EGL Initialization ---
static bool Ivy_EGL_Init(struct AppState *state)
{
    EGLint num_configs;
    EGLint attribs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };
    EGLint context_attribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };

    state->egl_display = eglGetDisplay((EGLNativeDisplayType)state->display);
    if (state->egl_display == EGL_NO_DISPLAY) {
        fprintf(stderr, "Failed to get EGL display.\n");
        return false;
    }

    if (!eglInitialize(state->egl_display, NULL, NULL)) {
        fprintf(stderr, "Failed init EGL.\n");
        return false;
    }

    eglBindAPI(EGL_OPENGL_ES_API);
    if (!eglChooseConfig(state->egl_display, attribs, &state->egl_config, 1, &num_configs) || num_configs < 1) {
        fprintf(stderr, "Failed to config EGL.\n");
        return false;
    }

    state->egl_context = eglCreateContext(state->egl_display, state->egl_config, EGL_NO_CONTEXT, context_attribs);
    if (state->egl_context == EGL_NO_CONTEXT) {
        fprintf(stderr, "Failed load EGL Context.\n");
        return false;
    }

    state->egl_window = wl_egl_window_create(state->surface, state->width, state->height);
    if (!state->egl_window) {
        fprintf(stderr, "Failed to open wl_egl_window.\n");
        return false;
    }

    state->egl_surface = eglCreateWindowSurface(state->egl_display, state->egl_config, state->egl_window, NULL);
    if (state->egl_surface == EGL_NO_SURFACE) {
        fprintf(stderr, "Failed load EGL Window Surface.\n");
        return false;
    }

    if (!eglMakeCurrent(state->egl_display, state->egl_surface, state->egl_surface, state->egl_context)) {
        fprintf(stderr, "Failed to enable EGL context.\n");
        return false;
    }

    glViewport(0, 0, state->width, state->height);
    return true;
}

bool Ivy_Window_Init(struct AppState *state, int width, int height, const char *title)
{
    state->width = width;
    state->height = height;
    state->running = true;

    state->display = wl_display_connect(NULL);
    if (!state->display) {
        fprintf(stderr, "Failed connect to display Wayland.\n");
        return false;
    }

    state->registry = wl_display_get_registry(state->display);
    wl_registry_add_listener(state->registry, &Ivy_Registry_Listener, state);
    wl_display_roundtrip(state->display);

    if (!state->compositor || !state->xdg_wm_base) {
        fprintf(stderr, "Wayland compositor or xdg_wm_base not found!.\n");
        return false;
    }

    xdg_wm_base_add_listener(state->xdg_wm_base, &Ivy_XdgWmBase_Listener, state);

    state->surface = wl_compositor_create_surface(state->compositor);

    struct wl_region *region = wl_compositor_create_region(state->compositor);
    wl_region_add(region, 0, 0, state->width, state->height);
    wl_surface_set_opaque_region(state->surface, region);
    wl_region_destroy(region);

    if (!Ivy_EGL_Init(state)) {
        return false;
    }

    state->cursor_theme = wl_cursor_theme_load(NULL, 24, state->shm);
    state->cursor_surface = wl_compositor_create_surface(state->compositor);

    state->xdg_surface = xdg_wm_base_get_xdg_surface(state->xdg_wm_base, state->surface);
    xdg_surface_add_listener(state->xdg_surface, &Ivy_Surface_Listener, state);

    state->xdg_toplevel = xdg_surface_get_toplevel(state->xdg_surface);
    xdg_toplevel_set_title(state->xdg_toplevel, title);
    xdg_toplevel_add_listener(state->xdg_toplevel, &Ivy_TopLevel_Listener, state);

    wl_surface_commit(state->surface);
    wl_display_roundtrip(state->display);

    return true;
}

void Ivy_Window_PollEvents(struct AppState *state)
{
    while (state->running && wl_display_dispatch(state->display) != -1)
    {}
}

void Ivy_Window_Cleanup(struct AppState *state)
{
    if (state->egl_display != EGL_NO_DISPLAY)
    {
        eglMakeCurrent(state->egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglDestroySurface(state->egl_display, state->egl_surface);
        eglDestroyContext(state->egl_display, state->egl_context);
        wl_egl_window_destroy(state->egl_window);
        eglTerminate(state->egl_display);
    }

    if (state->xdg_toplevel) xdg_toplevel_destroy(state->xdg_toplevel);
    if (state->xdg_surface) xdg_surface_destroy(state->xdg_surface);
    if (state->surface) wl_surface_destroy(state->surface);
    if (state->xdg_wm_base) xdg_wm_base_destroy(state->xdg_wm_base);
    if (state->compositor) wl_compositor_destroy(state->compositor);
    if (state->registry) wl_registry_destroy(state->registry);
    if (state->display) wl_display_disconnect(state->display);
}

