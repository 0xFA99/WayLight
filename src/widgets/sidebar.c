#include "ivy/types.h"
#include "ivy/theme.h"
#include "ivy/layout/layout.h"
#include "ivy/wayland/core.h"
#include "ivy/wayland/renderer.h"
#include "ivy/widgets/sidebar.h"
#include "ivy/components/button.h"

#include <wayland-client-protocol.h>
#include <wayland-egl-core.h>
#include <GLES3/gl3.h>

#include <string.h>
#include <stdio.h>

static void IvyWidget_SidebarFrameDone(void *data, struct wl_callback *callback, u32 callback_data)
{
    IvyWaylandCore  *core = data;
    IvyWidgetSidebar *sidebar = core->sidebar;

    wl_callback_destroy(callback);

    if (!core->sidebar_visible || !sidebar || !sidebar->base.layer_surface) return;

    struct wl_callback *next = wl_surface_frame(sidebar->base.surface);
    wl_callback_add_listener(next, &sidebar->base.listener.callback, core);

    Ivy_Widget_SidebarDraw(core, sidebar);
}

static void IvyWidget_SidebarSurfaceConfigure(void *data, struct zwlr_layer_surface_v1 *surface, u32 serial, u32 width, u32 height)
{
    IvyWaylandCore *core = data;
    IvyWidgetSidebar *sidebar = core->sidebar;

    zwlr_layer_surface_v1_ack_configure(surface, serial);

    if (width != sidebar->base.width || height != sidebar->base.height) {
        sidebar->base.width = (int)width;
        sidebar->base.height = (int)height;

        if (sidebar->base.egl_window) {
            wl_egl_window_resize(sidebar->base.egl_window, (int)width, sidebar->base.height, 0, 0);
        }
    }

    if (!sidebar->base.configured) {
        sidebar->base.configured = true;

        struct wl_callback *callback = wl_surface_frame(sidebar->base.surface);
        wl_callback_add_listener(callback, &sidebar->base.listener.callback, core);

        Ivy_Widget_SidebarDraw(core, sidebar);
    }
}

static void IvyWidget_SidebarSurfaceClosed(void *data, struct zwlr_layer_surface_v1 *surface)
{
    IvyWaylandCore *core = data;
    core->running = false;
}

static void IvySidebar_DrawButton(IvyWaylandCore *restrict core, IvyWidgetSidebar *restrict sidebar, IvyComponentButton *button)
{
    if (!button || !button->base.is_visible) return;

    const IvyRectangle btn_rect = button->base.rect;
    u32 btn_color;

    switch (button->state)
    {
        case IVY_BUTTON_STATE_HOVER:
            btn_color = Ivy_Theme_GetColor(IVY_COLOR_BUTTON_HOVER);
            break;

        case IVY_BUTTON_STATE_PRESSED:
            btn_color = Ivy_Theme_GetColor(IVY_COLOR_BUTTON_PRESSED);
            break;

        default:
            btn_color = Ivy_Theme_GetColor(IVY_COLOR_BUTTON_NORMAL);
            break;
    }

    Ivy_Wayland_RendererUpdateQuad(core, btn_rect, btn_color, button->radius, button->base.vertex_id, sidebar->base.width, sidebar->base.height);

    const float text_len_est = (float)(strlen(button->text) * 7);
    const float tx = btn_rect.position.x + (btn_rect.size.width - text_len_est) * 0.5f;
    const float ty = btn_rect.position.y + 14.0f;

    const u32 text_color = Ivy_Theme_GetColor(IVY_COLOR_TEXT_PRIMARY);

    Ivy_Wayland_RendererUpdateText(core, button->text, tx, ty, text_color, button->text_vertex_id, 32, (float)sidebar->base.width, (float)sidebar->base.height);
}

IvyWidgetSidebar *Ivy_Widget_SidebarCreate(IvyArenaLinear *restrict arena, IvyWaylandCore *restrict core, struct wl_compositor *restrict compositor, const char *restrict namespace)
{
    IVY_ASSERT(arena != NULL, "[WARNING] IvyArenaLinear is NULL!");
    IVY_ASSERT(core != NULL, "[WARNING] IvyWaylandCore is NULL!");
    IVY_ASSERT(compositor != NULL, "[WARNING] Compositor is NULL!");

    IvyWidgetSidebar *sidebar = Ivy_Arena_LinearAlloc(arena, sizeof(IvyWidgetSidebar));

    sidebar->base.width = 320;
    sidebar->base.height = 1080;
    sidebar->base.configured = false;
    sidebar->base.namespace = namespace;

    sidebar->base.surface = wl_compositor_create_surface(compositor);
    IVY_CHECK(sidebar->base.surface != NULL, "[ERROR] Failed to create Wayland surface for Sidebar!");

    sidebar->base.listener.callback = (struct wl_callback_listener) {
        .done = IvyWidget_SidebarFrameDone
    };

    sidebar->base.listener.surface = (struct zwlr_layer_surface_v1_listener) {
        .configure = IvyWidget_SidebarSurfaceConfigure,
        .closed = IvyWidget_SidebarSurfaceClosed
    };

    // Setup Layer
    sidebar->base.layer_surface = zwlr_layer_shell_v1_get_layer_surface(
        core->layer_shell, sidebar->base.surface, NULL,
        ZWLR_LAYER_SHELL_V1_LAYER_TOP, sidebar->base.namespace);

    zwlr_layer_surface_v1_set_anchor(sidebar->base.layer_surface,
        ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
        ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
        ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT);

    zwlr_layer_surface_v1_set_size(sidebar->base.layer_surface, sidebar->base.width, 0);
    zwlr_layer_surface_v1_set_exclusive_zone(sidebar->base.layer_surface, 0);
    zwlr_layer_surface_v1_add_listener(sidebar->base.layer_surface, &sidebar->base.listener.surface, core);

    sidebar->base.egl_window = wl_egl_window_create(sidebar->base.surface, sidebar->base.width, sidebar->base.height);
    sidebar->base.egl_surface = eglCreateWindowSurface(core->egl.display, core->egl.config, (EGLNativeWindowType)sidebar->base.egl_window, NULL);

    sidebar->quad_vertex_start = core->renderer.batcher.vertex_count;
    sidebar->text_vertex_start = core->renderer.text_batch.count;

    // Register Background Bar Quad
    Ivy_Wayland_RendererRegisterQuad(core, (IvyRectangle){.position = {0.f, 0.f}, .size = {(float)sidebar->base.width, (float)sidebar->base.height}}, 0.0f, (float)sidebar->base.width, (float)sidebar->base.height);

    // Setup Layout (Vertical)
    sidebar->layout = Ivy_Layout_Create(arena, IVY_LAYOUT_VERTICAL);
    Ivy_Layout_SetSpacing(sidebar->layout, 15.0f);
    Ivy_Layout_SetMargins(sidebar->layout, 15.0f, 40.0f, 15.0f, 15.0f);

    // Add Close Button
    sidebar->button = Ivy_Component_ButtonCreate(arena, core, "Close Sidebar", 4.0f, (float)sidebar->base.width, (float)sidebar->base.height);
    Ivy_Layout_AddComponent(sidebar->layout, arena, (IvyComponentBase *)sidebar->button, 0, IVY_ALIGN_RIGHT);

    sidebar->quad_vertex_count = core->renderer.batcher.vertex_count - sidebar->quad_vertex_start;
    sidebar->text_vertex_count = core->renderer.text_batch.count - sidebar->text_vertex_start;

    wl_surface_commit(sidebar->base.surface);

    return sidebar;
}

void Ivy_Widget_SidebarUpdate(IvyWaylandCore *restrict core, IvyWidgetSidebar *restrict sidebar, u32 button, u32 state)
{
    if (!sidebar || !core->sidebar_visible) return;

    bool clicked = false;
    bool state_changed = false;

    if (sidebar->button) {
        bool btn_clicked = false;
        if (Ivy_Component_ButtonUpdate(sidebar->button, core->pointer_x, core->pointer_y, core->pointer_in_sidebar, button, state, &btn_clicked)) {
            state_changed = true;
        }
        if (btn_clicked) clicked = true;
    }

    if (clicked) {
        Ivy_Widget_SidebarHandleClick(core, sidebar);
    } else if (state_changed) {
        Ivy_Widget_SidebarDraw(core, sidebar);
    }
}

void Ivy_Widget_SidebarDraw(IvyWaylandCore *restrict core, IvyWidgetSidebar *restrict sidebar)
{
    if (!sidebar->base.egl_surface || !core->sidebar_visible) return;

    eglMakeCurrent(core->egl.display, sidebar->base.egl_surface, sidebar->base.egl_surface, core->egl.context);

    glViewport(0, 0, sidebar->base.width, sidebar->base.height);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Update Sidebar Background Quad
    const IvyRectangle barRect = {.position = {0.f, 0.f}, .size = {(float)sidebar->base.width, (float)sidebar->base.height}};
    const u32 barColor = Ivy_Theme_GetColor(IVY_COLOR_BACKGROUND);
    Ivy_Wayland_RendererUpdateQuad(core, barRect, barColor, 0.0f, sidebar->quad_vertex_start, sidebar->base.width, sidebar->base.height);

    // Update Layout and Buttons
    const IvyRectangle layoutBounds = {.position = {0.f, 0.f}, .size = {(float)sidebar->base.width, (float)sidebar->base.height}};
    Ivy_Layout_UpdateGeometry(sidebar->layout, layoutBounds);

    IvySidebar_DrawButton(core, sidebar, sidebar->button);

    // Render Quads
    glUseProgram(core->renderer.rect_program);
    glBindBuffer(GL_ARRAY_BUFFER, core->egl.vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, core->renderer.batcher.vertex_count * sizeof(IvyQuad), core->renderer.batcher.vertex_buffer);
    glBindVertexArray(core->egl.vao);
    glDrawArrays(GL_TRIANGLES, (GLint)sidebar->quad_vertex_start, (GLsizei)sidebar->quad_vertex_count);

    // Render Text
    glUseProgram(core->renderer.text_program);
    glUniform1i(core->renderer.texture_loc, 0);

    Ivy_BatchText_GpuFlush(&core->renderer.text_batch);
    Ivy_BatchText_GpuDraw(&core->renderer.text_batch, sidebar->text_vertex_start, sidebar->text_vertex_count);

    glBindVertexArray(0);

    eglSwapBuffers(core->egl.display, sidebar->base.egl_surface);
}

void Ivy_Widget_SidebarUnload(void) {}

void Ivy_Widget_SidebarSetVisible(IvyWaylandCore *core, bool visible)
{
    if (core->sidebar_visible == visible) return;

    core->sidebar_visible = visible;
    IvyWidgetSidebar *sidebar = core->sidebar;
    if (!sidebar) return;

    if (visible) {
        sidebar->base.layer_surface = zwlr_layer_shell_v1_get_layer_surface(
            core->layer_shell, sidebar->base.surface, NULL,
            ZWLR_LAYER_SHELL_V1_LAYER_TOP, sidebar->base.namespace);

        zwlr_layer_surface_v1_set_anchor(sidebar->base.layer_surface,
            ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT);

        zwlr_layer_surface_v1_set_size(sidebar->base.layer_surface, sidebar->base.width, 0);
        zwlr_layer_surface_v1_set_exclusive_zone(sidebar->base.layer_surface, 0);
        zwlr_layer_surface_v1_add_listener(sidebar->base.layer_surface, &sidebar->base.listener.surface, core);

        sidebar->base.egl_window = wl_egl_window_create(sidebar->base.surface, sidebar->base.width, sidebar->base.height);
        sidebar->base.egl_surface = eglCreateWindowSurface(core->egl.display, core->egl.config, (EGLNativeWindowType)sidebar->base.egl_window, NULL);

        sidebar->base.configured = false;
        wl_surface_commit(sidebar->base.surface);
    } else {
        if (sidebar->base.egl_surface != EGL_NO_SURFACE) {
            eglDestroySurface(core->egl.display, sidebar->base.egl_surface);
            sidebar->base.egl_surface = EGL_NO_SURFACE;
        }
        if (sidebar->base.egl_window) {
            wl_egl_window_destroy(sidebar->base.egl_window);
            sidebar->base.egl_window = NULL;
        }
        if (sidebar->base.layer_surface) {
            zwlr_layer_surface_v1_destroy(sidebar->base.layer_surface);
            sidebar->base.layer_surface = NULL;
        }

        wl_surface_attach(sidebar->base.surface, NULL, 0, 0);
        wl_surface_commit(sidebar->base.surface);
    }
}

void Ivy_Widget_SidebarHandleClick(IvyWaylandCore *restrict core, IvyWidgetSidebar *restrict sidebar)
{
    printf("[IvyWidgets] Ivy_Widget_SidebarHandleClick: Close sidebar action triggered!\n");
    Ivy_Widget_SidebarSetVisible(core, false);
}
