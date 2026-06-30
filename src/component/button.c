#include "ivy/components/button.h"
#include "ivy/arena/linear.h"
#include "ivy/wayland/renderer.h"
#include <string.h>

IvyComponentButton *Ivy_Component_ButtonCreate(IvyArenaLinear *restrict arena, IvyWaylandCore *restrict core, const char *restrict text, const IvyRectangle rect, const float radius, const float width, const float height)
{
    IvyComponentButton *button = Ivy_Arena_LinearAllocZero(arena, sizeof(IvyComponentButton));

    button->base.rect = rect;
    button->state = IVY_BUTTON_STATE_NORMAL;
    button->base.is_visible = true;

    button->text = text;
    button->radius = radius;

    button->base.vertex_id = Ivy_Wayland_RendererRegisterQuad(core, rect, radius, width, height);

    const float text_len_est = (float)(strlen(text) * 7);
    const float tx = rect.position.x + (rect.size.width - text_len_est) * 0.5f;
    const float ty = rect.position.y + 14.0f;

    button->text_vertex_id = Ivy_Wayland_RendererRegisterText(core, text, tx, ty, 32, width, height);

    return button;
}

bool Ivy_Component_ButtonUpdate(IvyComponentButton *restrict button, const float pointer_x, const float pointer_y, const bool pointer_in_parent, const u32 mouse_button, const u32 mouse_state, bool *restrict out_clicked)
{
    if (!button) return false;
    if (out_clicked) *out_clicked = false;

    bool hover = false;
    if (pointer_in_parent) {
        const IvyRectangle r = button->base.rect;
        if (pointer_x >= r.position.x && pointer_x <= r.position.x + r.size.width &&
            pointer_y >= r.position.y && pointer_y <= r.position.y + r.size.height) {
            hover = true;
        }
    }

    const u32 prev_state = button->state;

    if (!hover) {
        button->state = IVY_BUTTON_STATE_NORMAL;
    } else {
        if (mouse_button == 0x110) { // BTN_LEFT
            if (mouse_state == 1) { // PRESSED
                button->state = IVY_BUTTON_STATE_PRESSED;
            } else if (mouse_state == 0) { // RELEASE
                if (button->state == IVY_BUTTON_STATE_PRESSED) {
                    if (out_clicked) *out_clicked = true;
                }
                button->state = IVY_BUTTON_STATE_HOVER;
            }
        } else {
            if (button->state != IVY_BUTTON_STATE_PRESSED) {
                button->state = IVY_BUTTON_STATE_HOVER;
            }
        }
    }

    return button->state != prev_state;
}
