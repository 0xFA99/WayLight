#include "ivy/fwd.h"
#include "ivy/types.h"
#include "ivy/arena/linear.h"
#include "ivy/wayland/core.h"
#include "ivy/wayland/listener.h"
#include "ivy/widgets/bar.h"
#include "ivy/widgets/sidebar.h"

#include <wayland-client-core.h>
#include <wayland-client-protocol.h>

void Ivy_Wayland_CoreInit(IvyWaylandCore *core)
{
    IVY_ASSERT(core != NULL, "[WARNING] IvyWaylandCore is NULL!");

    Ivy_Arena_LinearInit(&core->arena, 1024 * 1024);

    core->display = wl_display_connect(NULL);
    IVY_CHECK(core->display != NULL, "[ERROR] Failed to connect to Wayland display!");

    core->registry = wl_display_get_registry(core->display);
    Ivy_Wayland_RegistryListener(core->registry, core);

    wl_display_roundtrip(core->display);

    Ivy_EGL_Init(core);
    Ivy_Wayland_RendererInit(core); // 786432

    core->bar = Ivy_Widget_BarCreate(&core->arena, core, core->compositor, "IvyBar");

    core->sidebar_visible = true;
    core->sidebar = Ivy_Widget_SidebarCreate(&core->arena, core, core->compositor, "IvySidebar");
}

void Ivy_Wayland_CorePollEvents(IvyWaylandCore *core)
{
    IVY_ASSERT(core != NULL, "[WARNING] IvyWaylandCore is NULL!");
    core->running = true;

    while (core->running && wl_display_dispatch(core->display) != -1) {
        // Wayland event loop
    }
}

void Ivy_Wayland_CoreCleanup(IvyWaylandCore *core)
{
    IVY_ASSERT(core != NULL, "[WARNING] IvyWaylandCore is NULL!");

    if (core->pointer) wl_pointer_destroy(core->pointer);
    if (core->seat) wl_seat_destroy(core->seat);
    if (core->layer_shell) zwlr_layer_shell_v1_destroy(core->layer_shell);

    if (IVY_LIKELY(core->egl.display != EGL_NO_DISPLAY)) {
        eglMakeCurrent(core->egl.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglDestroyContext(core->egl.display, core->egl.context);
        eglTerminate(core->egl.display);
    }

    if (IVY_LIKELY(core->compositor)) wl_compositor_destroy(core->compositor);
    if (IVY_LIKELY(core->registry)) wl_registry_destroy(core->registry);
    if (IVY_LIKELY(core->display)) wl_display_disconnect(core->display);
}
