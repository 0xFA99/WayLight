#include "ivy/fwd.h"
#include "ivy/types.h"
#include "ivy/wayland/core.h"
#include "ivy/wayland/listener.h"
#include "ivy/widgets/bar.h"
#include "ivy/widgets/sidebar.h"

#include "wlr-layer-shell-unstable-v1-client-protocol.h"

#include <wayland-client-protocol.h>
#include <string.h>

static void IvyPointer_Enter(void *data, struct wl_pointer *pointer, u32 serial, struct wl_surface *surface, wl_fixed_t sx, wl_fixed_t sy)
{
    IvyWaylandCore *core = data;
    if (core->bar && surface == core->bar->base.surface) {
        core->pointer_in_bar = true;
        core->pointer_x = (float)wl_fixed_to_double(sx);
        core->pointer_y = (float)wl_fixed_to_double(sy);
        Ivy_Widget_BarUpdate(core, core->bar, 0, 0);
    } else if (core->sidebar && surface == core->sidebar->base.surface) {
        core->pointer_in_sidebar = true;
        core->pointer_x = (float)wl_fixed_to_double(sx);
        core->pointer_y = (float)wl_fixed_to_double(sy);
        Ivy_Widget_SidebarUpdate(core, core->sidebar, 0, 0);
    }
}

static void IvyPointer_Leave(void *data, struct wl_pointer *pointer, u32 serial, struct wl_surface *surface)
{
    IvyWaylandCore *core = data;
    if (core->bar && surface == core->bar->base.surface) {
        core->pointer_in_bar = false;
        Ivy_Widget_BarUpdate(core, core->bar, 0, 0);
    } else if (core->sidebar && surface == core->sidebar->base.surface) {
        core->pointer_in_sidebar = false;
        Ivy_Widget_SidebarUpdate(core, core->sidebar, 0, 0);
    }
}

static void IvyPointer_Motion(void *data, struct wl_pointer *pointer, u32 time, wl_fixed_t sx, wl_fixed_t sy)
{
    IvyWaylandCore *core = data;
    if (core->pointer_in_bar && core->bar) {
        core->pointer_x = (float)wl_fixed_to_double(sx);
        core->pointer_y = (float)wl_fixed_to_double(sy);
        Ivy_Widget_BarUpdate(core, core->bar, 0, 0);
    } else if (core->pointer_in_sidebar && core->sidebar) {
        core->pointer_x = (float)wl_fixed_to_double(sx);
        core->pointer_y = (float)wl_fixed_to_double(sy);
        Ivy_Widget_SidebarUpdate(core, core->sidebar, 0, 0);
    }
}

static void IvyPointer_Button(void *data, struct wl_pointer *pointer, u32 serial, u32 time, u32 button, u32 state)
{
    IvyWaylandCore *core = data;
    if (core->pointer_in_bar && core->bar) {
        Ivy_Widget_BarUpdate(core, core->bar, button, state);
    } else if (core->pointer_in_sidebar && core->sidebar) {
        Ivy_Widget_SidebarUpdate(core, core->sidebar, button, state);
    }
}

static void IvyPointer_Axis(void *data, struct wl_pointer *pointer, u32 time, u32 axis, wl_fixed_t value) {}
static void IvyPointer_Frame(void *data, struct wl_pointer *pointer) {}
static void IvyPointer_AxisSource(void *data, struct wl_pointer *pointer, u32 axis_source) {}
static void IvyPointer_AxisStop(void *data, struct wl_pointer *pointer, u32 time, u32 axis) {}
static void IvyPointer_AxisDiscrete(void *data, struct wl_pointer *pointer, u32 axis, i32 discrete) {}

static const struct wl_pointer_listener IvyPointerListener = {
    .enter = IvyPointer_Enter,
    .leave = IvyPointer_Leave,
    .motion = IvyPointer_Motion,
    .button = IvyPointer_Button,
    .axis = IvyPointer_Axis,
    .frame = IvyPointer_Frame,
    .axis_source = IvyPointer_AxisSource,
    .axis_stop = IvyPointer_AxisStop,
    .axis_discrete = IvyPointer_AxisDiscrete,
};

static void IvySeat_Capabilities(void *data, struct wl_seat *seat, u32 capabilities)
{
    IvyWaylandCore *core = data;

    if ((capabilities & WL_SEAT_CAPABILITY_POINTER) && !core->pointer) {
        core->pointer = wl_seat_get_pointer(seat);
        wl_pointer_add_listener(core->pointer, &IvyPointerListener, core);
    } else if (!(capabilities & WL_SEAT_CAPABILITY_POINTER) && core->pointer) {
        wl_pointer_destroy(core->pointer);
        core->pointer = NULL;
    }
}

static void IvySeat_Name(void *data, struct wl_seat *seat, const char *name) {}

static void IvyListener_RegistryGlobal(void *data, struct wl_registry *registry, u32 id, const char *interface, u32 version)
{
    IvyWaylandCore *core = (IvyWaylandCore *)data;

    if (strcmp(interface, wl_compositor_interface.name) == 0)
        core->compositor = wl_registry_bind(registry, id, &wl_compositor_interface, 4);

    else if (strcmp(interface, wl_shm_interface.name) == 0)
        core->shm = wl_registry_bind(registry, id, &wl_shm_interface, 1);

    else if (strcmp(interface, zwlr_layer_shell_v1_interface.name) == 0)
        core->layer_shell = wl_registry_bind(registry, id, &zwlr_layer_shell_v1_interface, 1);

    else if (strcmp(interface, wl_seat_interface.name) == 0) {
        core->seat = wl_registry_bind(registry, id, &wl_seat_interface, 1);
        Ivy_Wayland_SeatListener(core->seat, core);
    }
}

static void IvyListener_RegistryGlobalRemove(void *data, struct wl_registry *registry, u32 id) {}

void Ivy_Wayland_RegistryListener(struct wl_registry *registry, void *data)
{
    IvyWaylandCore *core = (IvyWaylandCore *)data;

    static const struct wl_registry_listener IvyRegistryListener = {
        .global = IvyListener_RegistryGlobal,
        .global_remove = IvyListener_RegistryGlobalRemove
    };

    wl_registry_add_listener(registry, &IvyRegistryListener, core);
}

void Ivy_Wayland_SeatListener(const struct wl_seat *seat, void *data)
{
    static const struct wl_seat_listener seat_listener = {
        .capabilities = IvySeat_Capabilities,
        .name = IvySeat_Name,
    };

    wl_seat_add_listener((struct wl_seat *)seat, &seat_listener, data);
}