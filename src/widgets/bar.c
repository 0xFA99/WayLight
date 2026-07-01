#include "ivy/types.h"
#include "ivy/theme.h"
#include "ivy/layout/layout.h"
#include "ivy/wayland/core.h"
#include "ivy/wayland/renderer.h"
#include "ivy/widgets/bar.h"
#include "ivy/components/button.h"

#include <wayland-client-protocol.h>
#include <wayland-egl-core.h>
#include <GLES3/gl3.h>
#include <string.h>
#include <stdio.h>

// #define IVY_WIDGET_BAR_HEIGHT 24
#define IVY_WIDGET_BAR_HEIGHT 64    // TEST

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
        bar->base.width = (int)width;
        bar->base.height = (int)height;

        if (bar->base.egl_window) {
            wl_egl_window_resize(bar->base.egl_window, (int)width, bar->base.height, 0, 0);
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

static void IvyBar_DrawButton(IvyWaylandCore *restrict core, IvyWidgetBar *restrict bar, IvyComponentButton *button)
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

    Ivy_Wayland_RendererUpdateQuad(core, btn_rect, btn_color, button->radius, button->base.vertex_id, bar->base.width, bar->base.height);

    const float text_len_est = (float)(strlen(button->text) * 7);
    const float tx = btn_rect.position.x + (btn_rect.size.width - text_len_est) * 0.5f;
    const float ty = btn_rect.position.y + 14.0f;

    const u32 text_color = Ivy_Theme_GetColor(IVY_COLOR_TEXT_PRIMARY);

    Ivy_Wayland_RendererUpdateText(core, button->text, tx, ty, text_color, button->text_vertex_id, 32, (float)bar->base.width, (float)bar->base.height);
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

    // Setup Layout
    bar->layout = Ivy_Layout_Create(arena, IVY_LAYOUT_HORIZONTAL);
    Ivy_Layout_SetSpacing(bar->layout, 4.0f);   // TEST
    Ivy_Layout_SetMargins(bar->layout, 12.0f, 0.0f, 24.0f, 8.0f);   // TEST

    // Button 1
    const IvyRectangle buttonRect = {.position = {0.0f, 0.0f}, .size = {160.0f, 20.0f}};
    bar->button = Ivy_Component_ButtonCreate(arena, core, "Change Theme", buttonRect, 4.0f, (float)bar->base.width, (float)bar->base.height);
    Ivy_Layout_AddComponent(bar->layout, arena, (IvyComponentBase *)bar->button, 0, IVY_ALIGN_VCENTER);

    // Button 2
    const IvyRectangle buttonRect2 = {.position = {0.0f, 0.0f}, .size = {120.0f, 20.0f}};
    bar->button2 = Ivy_Component_ButtonCreate(arena, core, "Layout Test", buttonRect2, 4.0f, (float)bar->base.width, (float)bar->base.height);
    Ivy_Layout_AddComponent(bar->layout, arena, (IvyComponentBase *)bar->button2, 1, IVY_ALIGN_VCENTER);

    wl_surface_commit(bar->base.surface);

    return bar;
}

void Ivy_Widget_BarUpdate(IvyWaylandCore *restrict core, IvyWidgetBar *restrict bar, u32 button, u32 state)
{
    if (!bar) return;

    bool clicked = false;
    bool btn2_clicked = false;
    bool state_changed = false;

    if (bar->button) {
        bool btn_clicked = false;
        if (Ivy_Component_ButtonUpdate(bar->button, core->pointer_x, core->pointer_y, core->pointer_in_bar, button, state, &btn_clicked)) {
            state_changed = true;
        }
        if (btn_clicked) clicked = true;
    }

    if (bar->button2) {
        bool b2_clicked = false;
        if (Ivy_Component_ButtonUpdate(bar->button2, core->pointer_x, core->pointer_y, core->pointer_in_bar, button, state, &b2_clicked)) {
            state_changed = true;
        }
        if (b2_clicked) btn2_clicked = true;
    }

    if (clicked) {
        Ivy_Widget_BarHandleClick(core, bar);
    }
    else if (btn2_clicked) {
        printf("TEST BUTTON 2\n");
        Ivy_Widget_BarDraw(core, bar);
    }
    else if (state_changed) {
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

    // Update Bar Background Quad
    const IvyRectangle barRect = {.position = {0.f, 0.f}, .size = {(float)bar->base.width, (float)bar->base.height}};
    const u32 barColor = Ivy_Theme_GetColor(IVY_COLOR_BACKGROUND);
    Ivy_Wayland_RendererUpdateQuad(core, barRect, barColor, 0.0f, bar->quad_vertex_start, bar->base.width, bar->base.height);

    // Update Layout and Buttons
    const IvyRectangle layoutBounds = {.position = {0.f, 0.f}, .size = {(float)bar->base.width, (float)bar->base.height}};
    Ivy_Layout_UpdateGeometry(bar->layout, layoutBounds);

    IvyBar_DrawButton(core, bar, bar->button);
    IvyBar_DrawButton(core, bar, bar->button2);

    // Render Quads
    glUseProgram(core->renderer.rect_program);
    glBindBuffer(GL_ARRAY_BUFFER, core->egl.vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, core->renderer.batcher.vertex_count * sizeof(IvyQuad), core->renderer.batcher.vertex_buffer);
    glBindVertexArray(core->egl.vao);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)core->renderer.batcher.vertex_count);

    // Render Text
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
