#include "ivy/widgets/bar.h"
#include "ivy/wayland/core.h"
#include "ivy/components/button.h"
#include "ivy/theme.h"
#include "ivy/wayland/renderer.h"

#include <wayland-client-protocol.h>
#include <wayland-egl-core.h>
#include <GLES3/gl3.h>
#include <string.h>
#include <stdio.h>

#define IVY_WIDGET_BAR_HEIGHT 24

static void IvyWidget_BarFrameDone(void *data, struct wl_callback *callback, u32 callback_data)
{
    IvyWaylandCore  *core = data;
    IvyWidgetBar    *bar = core->bar;

    wl_callback_destroy(callback);

    struct wl_callback *next = wl_surface_frame(bar->base.surface);
    wl_callback_add_listener(next, &bar->base.listener.callback, core);

    Ivy_Widget_BarDraw(core, bar);
}

static void IvyWidget_BarSurfaceConfigure(void *data, struct zwlr_layer_surface_v1 *surface, u32 serial, u32 width, u32 height)
{
    IvyWaylandCore *core = data;
    IvyWidgetBar *bar = core->bar;

    zwlr_layer_surface_v1_ack_configure(surface, serial);

    if (width != bar->base.width || height != bar->base.height) {
        bar->base.width = width;
        bar->base.height = height;

        if (bar->base.egl_window) {
            wl_egl_window_resize(bar->base.egl_window, width, bar->base.height, 0, 0);
        }
    }

    if (!bar->base.configured) {
        bar->base.configured = true;

        struct wl_callback *callback = wl_surface_frame(bar->base.surface);
        wl_callback_add_listener(callback, &bar->base.listener.callback, core);

        Ivy_Widget_BarDraw(core, bar);
    }
}

static void IvyWidget_BarSurfaceClosed(void *data, struct zwlr_layer_surface_v1 *surface)
{
    IvyWaylandCore *core = data;
    core->running = false;
}

IvyWidgetBar *Ivy_Widget_BarCreate(IvyArenaLinear *restrict arena, IvyWaylandCore *restrict core, struct wl_compositor *restrict compositor, const char *restrict namespace)
{
    IVY_ASSERT(arena != NULL, "[WARNING] IvyArenaLinear is NULL!");
    IVY_ASSERT(core != NULL, "[WARNING] IvyWaylandCore is NULL!");
    IVY_ASSERT(compositor != NULL, "[WARNING] Compositor is NULL!");

    IvyWidgetBar *bar = Ivy_Arena_LinearAlloc(arena, sizeof(IvyWidgetBar));

    bar->base.width = 1920;
    bar->base.height = IVY_WIDGET_BAR_HEIGHT;

    bar->base.surface = wl_compositor_create_surface(compositor);

    bar->base.listener.callback = (struct wl_callback_listener) {
        .done = IvyWidget_BarFrameDone
    };

    bar->base.listener.surface = (struct zwlr_layer_surface_v1_listener) {
        .configure = IvyWidget_BarSurfaceConfigure,
        .closed = IvyWidget_BarSurfaceClosed
    };

    // Setup Layer
    bar->base.namespace = namespace;
    bar->base.layer_surface = zwlr_layer_shell_v1_get_layer_surface(
        core->layer_shell, bar->base.surface, NULL,
        ZWLR_LAYER_SHELL_V1_LAYER_TOP, bar->base.namespace);

    zwlr_layer_surface_v1_set_anchor(bar->base.layer_surface,
        ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
        ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
        ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);

    zwlr_layer_surface_v1_set_size(bar->base.layer_surface, 0, IVY_WIDGET_BAR_HEIGHT);
    zwlr_layer_surface_v1_set_exclusive_zone(bar->base.layer_surface, IVY_WIDGET_BAR_HEIGHT);
    zwlr_layer_surface_v1_add_listener(bar->base.layer_surface, &bar->base.listener.surface, core);

    bar->base.egl_window = wl_egl_window_create(bar->base.surface, bar->base.width, bar->base.height);
    bar->base.egl_surface = eglCreateWindowSurface(core->egl.display, core->egl.config, (EGLNativeWindowType)bar->base.egl_window, NULL);

    // Register Background Bar Quad
    bar->quad_vertex_start = Ivy_Wayland_RendererRegisterQuad(core, (IvyRectangle){.position = {0.f, 0.f}, .size = {(float)bar->base.width, (float)bar->base.height}}, 0.0f, (float)bar->base.width, (float)bar->base.height);

    // Register Button
    IvyRectangle btn_rect = {.position = {12.0f, 2.0f}, .size = {100.0f, 20.0f}};
    bar->button = Ivy_Component_ButtonCreate(arena, core, "Click Me", btn_rect, 4.0f, (float)bar->base.width, (float)bar->base.height);

    wl_surface_commit(bar->base.surface);

    return bar;
}

void Ivy_Widget_BarUpdate(IvyWaylandCore *restrict core, IvyWidgetBar *restrict bar, u32 button, u32 state)
{
    if (!bar || !bar->button) return;

    bool clicked = false;
    bool state_changed = Ivy_Component_ButtonUpdate(bar->button, core->pointer_x, core->pointer_y, core->pointer_in_bar, button, state, &clicked);

    if (clicked) {
        Ivy_Widget_BarHandleClick(core, bar);
    } else if (state_changed) {
        Ivy_Widget_BarDraw(core, bar);
    }
}

void Ivy_Widget_BarDraw(IvyWaylandCore *restrict core, IvyWidgetBar *restrict bar)
{
    if (!bar->base.egl_surface) return;

    eglMakeCurrent(core->egl.display, bar->base.egl_surface, bar->base.egl_surface, core->egl.context);

    glViewport(0, 0, bar->base.width, bar->base.height);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // 1. Update Bar Background Quad
    IvyRectangle bar_rect = {.position = {0.f, 0.f}, .size = {(float)bar->base.width, (float)bar->base.height}};
    u32 bar_color = Ivy_Theme_GetColor(IVY_COLOR_BACKGROUND);
    Ivy_Wayland_RendererUpdateQuad(core, bar_rect, bar_color, 0.0f, bar->quad_vertex_start, bar->base.width, bar->base.height);

    // 2. Update Button Quad and Text
    if (bar->button && bar->button->base.is_visible) {
        IvyRectangle btn_rect = bar->button->base.rect;
        u32 btn_color;
        switch (bar->button->state) {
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

        Ivy_Wayland_RendererUpdateQuad(core, btn_rect, btn_color, bar->button->radius, bar->button->base.vertex_id, bar->base.width, bar->base.height);

        // Center text in button
        float text_len_est = (float)(strlen(bar->button->text) * 7);
        float tx = btn_rect.position.x + (btn_rect.size.width - text_len_est) * 0.5f;
        float ty = btn_rect.position.y + 14.0f; // vertical offset for baseline

        u32 text_color = Ivy_Theme_GetColor(IVY_COLOR_TEXT_PRIMARY);
        Ivy_Wayland_RendererUpdateText(core, bar->button->text, tx, ty, text_color, bar->button->text_vertex_id, 32, bar->base.width, bar->base.height);
    }

    // 3. Render Quads
    glUseProgram(core->renderer.rect_program);
    glBindBuffer(GL_ARRAY_BUFFER, core->egl.vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, core->renderer.batcher.vertex_count * sizeof(IvyQuad), core->renderer.batcher.vertex_buffer);
    glBindVertexArray(core->egl.vao);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)core->renderer.batcher.vertex_count);

    // 4. Render Text
    glUseProgram(core->renderer.text_program);
    glUniform1i(core->renderer.texture_loc, 0);

    Ivy_BatchText_GpuFlush(&core->renderer.text_batch);
    Ivy_BatchText_GpuDraw(&core->renderer.text_batch, 0, core->renderer.text_batch.count);

    glBindVertexArray(0);

    eglSwapBuffers(core->egl.display, bar->base.egl_surface);
}

void Ivy_Widget_BarUnload(void) {}

void Ivy_Widget_BarHandleClick(IvyWaylandCore *restrict core, IvyWidgetBar *restrict bar)
{
    printf("[IvyWidgets] Ivy_Widget_BarHandleClick: Action triggered!\n");

    // Toggle Dark / Light Theme
    static bool is_dark = true;
    is_dark = !is_dark;
    Ivy_Theme_Set(is_dark ? IVY_THEME_DARK : IVY_THEME_LIGHT);

    Ivy_Widget_BarDraw(core, bar);
}
