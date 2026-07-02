#ifndef IVY_WIDGET_SIDEBAR_H
#define IVY_WIDGET_SIDEBAR_H

#include "ivy/fwd.h"
#include "ivy/types.h"
#include "ivy/widgets/base.h"

#ifdef __cplusplus
extern "C" {
#endif

struct IvyWidgetSidebar {
    IvyWidgetBase base;

    u32 quad_vertex_start;
    u32 quad_vertex_count;

    u32 text_vertex_start;
    u32 text_vertex_count;

    IvyLayout           *layout;
    IvyComponentButton  *button;
};

IvyWidgetSidebar *Ivy_Widget_SidebarCreate(IvyArenaLinear *restrict arena, IvyWaylandCore *restrict core, struct wl_compositor *restrict compositor, const char *restrict namespace);
void Ivy_Widget_SidebarUpdate(IvyWaylandCore *restrict core, IvyWidgetSidebar *restrict sidebar, u32 button, u32 state);
void Ivy_Widget_SidebarDraw(IvyWaylandCore *restrict core, IvyWidgetSidebar *restrict sidebar);
void Ivy_Widget_SidebarUnload(void);

void Ivy_Widget_SidebarSetVisible(IvyWaylandCore *core, bool visible);
void Ivy_Widget_SidebarHandleClick(IvyWaylandCore *restrict core, IvyWidgetSidebar *restrict sidebar);

#ifdef __cplusplus
}
#endif

#endif
