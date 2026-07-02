#include "ivy/components/button.h"
#include "ivy/arena/linear.h"
#include "ivy/wayland/renderer.h"
#include "ivy/wayland/core.h"

static float s_get_text_width(const char *text, const stbtt_bakedchar *cdata)
{
    float text_width = 0.0f;
    if (text && cdata) {
        for (int i = 0; text[i] != '\0'; ++i) {
            int ch = (unsigned char)text[i];
            if (ch >= 32 && ch < 128) {
                text_width += cdata[ch - 32].xadvance;
            }
        }
    }
    return text_width;
}

IvyComponentButton *Ivy_Component_ButtonCreate(IvyArenaLinear *restrict arena, IvyWaylandCore *restrict core, const char *restrict text, const float radius, const float width, const float height)
{
    IvyComponentButton *button = Ivy_Arena_LinearAllocZero(arena, sizeof(IvyComponentButton));

    const float btn_w = (float)(s_get_text_width(text, core->renderer.font_cdata) + 24.0f);
    const float btn_h = 20.0f;
    const IvyRectangle rect = {
        .position = {0.0f, 0.0f},
        .size     = {btn_w, btn_h}
    };

    button->base.rect = rect;
    button->state = IVY_BUTTON_STATE_NORMAL;
    button->base.is_visible = true;

    button->text = text;
    button->radius = radius;

    button->base.vertex_id = Ivy_Wayland_RendererRegisterQuad(core, rect, radius, width, height);

    const float text_len_est = s_get_text_width(text, core->renderer.font_cdata);
    const float tx = rect.position.x + (rect.size.width - text_len_est) * 0.5f;
    const float ty = rect.position.y + 14.0f;

    button->text_vertex_id = Ivy_Wayland_RendererRegisterText(core, text, tx, ty, 32, width, height);

    return button;
}

void Ivy_Component_ButtonSetText(IvyComponentButton *button, IvyWaylandCore *core, const char *text)
{
    IVY_ASSERT(button != NULL, "[Button] SetText with NULL button.");
    button->text = text;
    float text_width = s_get_text_width(text, core->renderer.font_cdata);
    button->base.rect.size.width = text_width + 24.0f;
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
