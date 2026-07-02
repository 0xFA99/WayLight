#ifndef IVY_COMPONENT_BUTTON_H
#define IVY_COMPONENT_BUTTON_H

#include "ivy/fwd.h"
#include "ivy/components/base.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    IVY_BUTTON_STATE_NORMAL = 0,
    IVY_BUTTON_STATE_HOVER,
    IVY_BUTTON_STATE_PRESSED,
    IVY_BUTTON_STATE_MAX
} IvyButtonState;

struct IvyComponentButton {
    IvyComponentBase    base;
    const char          *text;
    u32                 text_vertex_id;
    float               radius;
    u32                 state;
};

IvyComponentButton *Ivy_Component_ButtonCreate(IvyArenaLinear *restrict arena, IvyWaylandCore *restrict core, const char *restrict text, float radius, float width, float height);
bool Ivy_Component_ButtonUpdate(IvyComponentButton *restrict button, float pointer_x, float pointer_y, bool pointer_in_parent, u32 mouse_button, u32 mouse_state, bool *restrict out_clicked);
void Ivy_Component_ButtonSetText(IvyComponentButton *button, IvyWaylandCore *core, const char *text);

#ifdef __cplusplus
}
#endif

#endif