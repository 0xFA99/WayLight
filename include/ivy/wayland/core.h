#ifndef IVY_WAYLAND_CORE_H
#define IVY_WAYLAND_CORE_H

#include "ivy/fwd.h"
#include "ivy/egl.h"
#include "ivy/theme.h"
#include "ivy/wayland/renderer.h"
#include "ivy/arena/linear.h"

#include "wlr-layer-shell-unstable-v1-client-protocol.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

struct IvyWaylandCore {
    IvyArenaLinear arena;

    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct wl_shm *shm;

    struct zwlr_layer_shell_v1 *layer_shell;

    struct wl_seat *seat;
    struct wl_pointer *pointer;
    float pointer_x;
    float pointer_y;
    bool pointer_in_bar;
    bool pointer_in_sidebar;
    bool sidebar_visible;

    // Widgets
    IvyWidgetBar *bar;
    IvyWidgetSidebar *sidebar;

    IvyWaylandRenderer renderer;

    IvyTheme theme;

    IvyEGL egl;

    bool running;
};

void Ivy_Wayland_CoreInit(IvyWaylandCore *core);
void Ivy_Wayland_CorePollEvents(IvyWaylandCore *core);
void Ivy_Wayland_CoreCleanup(IvyWaylandCore *core);

#ifdef __cplusplus
}
#endif

#endif