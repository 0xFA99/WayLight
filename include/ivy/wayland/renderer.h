#ifndef IVY_WAYLAND_RENDERER_H
#define IVY_WAYLAND_RENDERER_H

#include "ivy/fwd.h"
#include "ivy/types.h"
#include "ivy/math.h"

#include "external/stb_truetype.h"
#include "ivy/batcher/text.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define IVY_RENDERER_BATCH_MAX 65536

typedef struct {
    IvyQuad vertex_buffer[IVY_RENDERER_BATCH_MAX];
    u32 vertex_count;
} IvyBatcher;

struct IvyWaylandRenderer {
    u32 rect_program;
    u32 text_program;
    u32 font_texture;

    int texture_loc;
    int texture_icon_loc;

    stbtt_bakedchar font_cdata[96];

    IvyBatcher batcher;
    bool is_dirty;

    struct IvyBatchText text_batch;
};

void Ivy_Wayland_RendererInit(IvyWaylandCore *core);
void Ivy_Wayload_RendererUnload(const IvyWaylandCore *core);

u32 Ivy_Wayland_RendererRegisterQuad(IvyWaylandCore *core, IvyRectangle rect, float radius, float width, float height);
void Ivy_Wayland_RendererUpdateQuad(IvyWaylandCore *core, IvyRectangle rect, u32 color, float radius, u32 id, u32 width, u32 height);
u32 Ivy_Wayland_RendererRegisterText(IvyWaylandCore *core, const char *text, float x, float y, u32 max_len, float width, float height);
void Ivy_Wayland_RendererUpdateText(IvyWaylandCore *core, const char *text, float x, float y, u32 color, u32 id, u32 max_len, float width, float height);


#ifdef __cplusplus
}
#endif

#endif