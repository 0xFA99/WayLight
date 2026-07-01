#include "ivy/arena/linear.h"
#include "ivy/batcher/text.h"
#include "ivy/math.h"

#include <GLES3/gl3.h>
#include <stddef.h>
#include <string.h>

IVY_INLINE float s_ndcx(float px, float w) { return (px / w) * 2.0f - 1.0f; }
IVY_INLINE float s_ndcy(float py, float h) { return 1.0f - (py / h) * 2.0f; }

static void s_setup_attribs(void)
{
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (const void *)offsetof(IvyQuad, rect.position.x));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(IvyQuad), (const void *)offsetof(IvyQuad, color));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (const void *)offsetof(IvyQuad, u));

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (const void *)offsetof(IvyQuad, rect.size.width));

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (const void *)offsetof(IvyQuad, radius));
}

IVY_INLINE void s_write_glyph(IvyQuad *dst, float lx, float rx, float ty, float by, u32 color, float s0, float s1, float t0, float t1)
{
    dst[0] = (IvyQuad){ .rect = {{lx, by}, {0.f, 0.f}}, .color = color, .u = s0, .v = t1, .radius = 0.f }; // BL
    dst[1] = (IvyQuad){ .rect = {{rx, by}, {0.f, 0.f}}, .color = color, .u = s1, .v = t1, .radius = 0.f }; // BR
    dst[2] = (IvyQuad){ .rect = {{lx, ty}, {0.f, 0.f}}, .color = color, .u = s0, .v = t0, .radius = 0.f }; // TL
    dst[3] = (IvyQuad){ .rect = {{lx, ty}, {0.f, 0.f}}, .color = color, .u = s0, .v = t0, .radius = 0.f }; // TL
    dst[4] = (IvyQuad){ .rect = {{rx, by}, {0.f, 0.f}}, .color = color, .u = s1, .v = t1, .radius = 0.f }; // BR
    dst[5] = (IvyQuad){ .rect = {{rx, ty}, {0.f, 0.f}}, .color = color, .u = s1, .v = t0, .radius = 0.f }; // TR
}

void Ivy_BatchText_Init(struct IvyBatchText *batch, IvyArenaLinear *arena, u32 capacity, const stbtt_bakedchar *cdata, u32 atlas_tex)
{
    IVY_ASSERT(batch     != NULL, "[BatchText] Init with NULL batch.");
    IVY_ASSERT(arena     != NULL, "[BatchText] Init with NULL arena.");
    IVY_ASSERT(cdata     != NULL, "[BatchText] Init with NULL cdata.");
    IVY_ASSERT(atlas_tex != 0,    "[BatchText] Init with invalid atlas texture.");

    if (IVY_UNLIKELY(capacity == 0)) capacity = IVY_BATCH_VERTS_PER_QUAD * 4096;

    batch->vertices = (IvyQuad *)Ivy_Arena_LinearAllocAlign(arena, capacity * sizeof(IvyQuad), _Alignof(IvyQuad));
    IVY_CHECK(batch->vertices != NULL, "[BatchText] Arena OOM — requested %zu bytes.", (usize)capacity * sizeof(IvyQuad));

    batch->cdata     = cdata;
    batch->capacity  = capacity;
    batch->count     = 0;
    batch->vao       = 0;
    batch->vbo       = 0;
    batch->atlas_tex = atlas_tex;

    Ivy_BatchText_ResetRange(batch);
}

void Ivy_BatchText_GpuInit(struct IvyBatchText *batch)
{
    IVY_ASSERT(batch != NULL,           "[BatchText] GpuInit with NULL batch.");
    IVY_ASSERT(batch->vertices != NULL, "[BatchText] GpuInit before Ivy_BatchText_Init.");

    glGenVertexArrays(1, &batch->vao);
    glBindVertexArray(batch->vao);

    glGenBuffers(1, &batch->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, batch->vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(batch->capacity * sizeof(IvyQuad)), NULL, GL_DYNAMIC_DRAW);

    s_setup_attribs();

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Ivy_BatchText_Destroy(struct IvyBatchText *batch)
{
    IVY_ASSERT(batch != NULL, "[BatchText] Destroy NULL batch.");

    if (IVY_LIKELY(batch->vbo)) { glDeleteBuffers(1,      &batch->vbo); }
    if (IVY_LIKELY(batch->vao)) { glDeleteVertexArrays(1, &batch->vao); }

    memset(batch, 0, sizeof(*batch));
}

void Ivy_BatchText_Reset(struct IvyBatchText *batch)
{
    IVY_ASSERT(batch != NULL, "[BatchText] Reset NULL batch.");
    batch->count = 0;
    Ivy_BatchText_ResetRange(batch);
}

void Ivy_BatchText_ResetRange(struct IvyBatchText *batch)
{
    batch->dirty_start = IVY_BATCH_INVALID_ID;
    batch->dirty_end   = 0;
}

void Ivy_BatchText_GpuFlush(struct IvyBatchText *batch)
{
    IVY_ASSERT(batch != NULL, "[BatchText] GpuFlush NULL batch.");

    if (batch->dirty_start == IVY_BATCH_INVALID_ID || batch->count == 0) return;

    u32 vertices_to_upload = batch->dirty_end - batch->dirty_start;

    glBindBuffer(GL_ARRAY_BUFFER, batch->vbo);

    glBufferSubData(GL_ARRAY_BUFFER,
                    (GLintptr)(batch->dirty_start * sizeof(IvyQuad)),
                    (GLsizeiptr)(vertices_to_upload * sizeof(IvyQuad)),
                    &batch->vertices[batch->dirty_start]);

    glBindBuffer(GL_ARRAY_BUFFER, 0);

    Ivy_BatchText_ResetRange(batch);
}

void Ivy_BatchText_GpuDraw(const struct IvyBatchText *batch, u32 start, u32 count)
{
    IVY_ASSERT(batch != NULL, "[BatchText] GpuDraw NULL batch.");

    if (IVY_UNLIKELY(count == 0 || batch->count == 0)) return;

    IVY_ASSERT(start + count <= batch->count, "[BatchText] GpuDraw range [%u, %u) exceeds count %u.", start, start + count, batch->count);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, batch->atlas_tex);

    glBindVertexArray(batch->vao);
    glDrawArrays(GL_TRIANGLES, (GLint)start, (GLsizei)count);
    glBindVertexArray(0);
}

u32 Ivy_BatchText_Push(struct IvyBatchText *batch,
                        const char *text, float x, float y,
                        u32 color, u32 max_len,
                        float win_w, float win_h)
{
    IVY_ASSERT(batch   != NULL, "[BatchText] Push on NULL batch.");
    IVY_ASSERT(max_len  > 0,    "[BatchText] Push with zero max_len.");

    if (IVY_UNLIKELY(Ivy_BatchText_WouldOverflow(batch, max_len)))
        IVY_ASSERT(false, "[BatchText] Push — no room for %u chars (%u / %u vertices used).", max_len, batch->count, batch->capacity);

    const u32 id  = batch->count;
    batch->count += IVY_BATCH_TEXT_VERTS(max_len);

    Ivy_BatchText_Update(batch, id, text, x, y, color, max_len, win_w, win_h);
    return id;
}

void Ivy_BatchText_Update(struct IvyBatchText *batch, u32 id,
                           const char *text, float x, float y,
                           u32 color, u32 max_len,
                           float win_w, float win_h)
{
    IVY_ASSERT(batch != NULL, "[BatchText] Update on NULL batch.");

    if (IVY_UNLIKELY(id == IVY_BATCH_INVALID_ID || id + IVY_BATCH_TEXT_VERTS(max_len) > batch->count)) return;

    const u32 text_len = text ? (u32)strnlen(text, max_len) : 0u;

    float xpos = x;
    float ypos = y;
    u32   vi   = id;

    for (u32 i = 0; i < max_len; ++i, vi += IVY_BATCH_VERTS_PER_QUAD) {
        if (i < text_len) {
            const int ch = (unsigned char)text[i];

            const int g = (ch >= IVY_BATCH_FONT_FIRST_CHAR && ch <  IVY_BATCH_FONT_FIRST_CHAR + IVY_BATCH_FONT_CHAR_COUNT)
                        ? ch
                        : IVY_BATCH_FONT_FIRST_CHAR;

            stbtt_aligned_quad q;
            stbtt_GetBakedQuad(batch->cdata,
                               IVY_BATCH_FONT_ATLAS_W,
                               IVY_BATCH_FONT_ATLAS_H,
                               g - IVY_BATCH_FONT_FIRST_CHAR,
                               &xpos, &ypos,
                               &q,
                               1);

            s_write_glyph(batch->vertices + vi,
                          s_ndcx(q.x0, win_w), s_ndcx(q.x1, win_w),
                          s_ndcy(q.y0, win_h), s_ndcy(q.y1, win_h),
                          color,
                          q.s0, q.s1, q.t0, q.t1);
        } else {
            memset(batch->vertices + vi, 0, IVY_BATCH_VERTS_PER_QUAD * sizeof(IvyQuad));
        }
    }

    u32 slot_start = id;
    u32 slot_end   = id + IVY_BATCH_TEXT_VERTS(max_len);

    if (slot_start < batch->dirty_start) batch->dirty_start = slot_start;
    if (slot_end > batch->dirty_end)     batch->dirty_end   = slot_end;
}