#ifndef IVY_WIDGET_BAR_H
#define IVY_WIDGET_BAR_H

#include "ivy/fwd.h"
#include "ivy/types.h"
#include "ivy/widgets/base.h"
#include "ivy/layout/layout.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IVY_BAR_BUTTONS_MAX 3

struct IvyWidgetBar {
    IvyWidgetBase base;

    u32 quad_vertex_start;
    u32 quad_vertex_count;

    u32 text_vertex_start;
    u32 text_vertex_count;

    IvyLayout           *layout;
    IvyComponentButton  *buttons[IVY_BAR_BUTTONS_MAX];
};

IvyWidgetBar *Ivy_Widget_BarCreate(IvyArenaLinear *restrict arena, IvyWaylandCore *restrict core, struct wl_compositor *restrict compositor, const char *restrict namespace);
void Ivy_Widget_BarUpdate(IvyWaylandCore *restrict core, IvyWidgetBar *restrict bar, u32 button, u32 state);
void Ivy_Widget_BarDraw(IvyWaylandCore *restrict core, IvyWidgetBar *restrict bar);
void Ivy_Widget_BarUnload(void);

// Cukup satu fungsi handle click, bedakan lewat clicked_index
void Ivy_Widget_BarHandleClick(IvyWaylandCore *restrict core, IvyWidgetBar *restrict bar, int clicked_index);

#ifdef __cplusplus
}
#endif

#endif