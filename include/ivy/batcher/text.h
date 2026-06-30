#ifndef IVY_BATCHER_TEXT_H
#define IVY_BATCHER_TEXT_H

#include "ivy/fwd.h"
#include "ivy/types.h"
#include "ivy/batcher/types.h"

#include "external/stb_truetype.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

struct IvyBatchText {
    IvyQuad               *vertices;
    const stbtt_bakedchar *cdata;
    u32                    capacity;
    u32                    count;
    u32                    vao, vbo;
    u32                    atlas_tex;

    u32                    dirty_start;
    u32                    dirty_end;
};
IVY_ASSERT_STATIC(sizeof(struct IvyBatchText) == 48, "[BatchText] IvyBatchText must be 48 bytes due to range tracking optimization.");

void Ivy_BatchText_Init(struct IvyBatchText *batch, IvyArenaLinear *arena, u32 capacity, const stbtt_bakedchar *cdata, u32 atlas_tex);
void Ivy_BatchText_GpuInit(struct IvyBatchText *batch);
void Ivy_BatchText_Destroy(struct IvyBatchText *batch);
void Ivy_BatchText_Reset(struct IvyBatchText *batch);
void Ivy_BatchText_ResetRange(struct IvyBatchText *batch);

void Ivy_BatchText_GpuFlush(struct IvyBatchText *batch);
void Ivy_BatchText_GpuDraw(const struct IvyBatchText *batch, u32 start, u32 count);

u32  Ivy_BatchText_Push(struct IvyBatchText *batch, const char *text, float x, float y, u32 color, u32 max_len, float win_w, float win_h);
void Ivy_BatchText_Update(struct IvyBatchText *batch, u32 id, const char *text, float x, float y, u32 color, u32 max_len, float win_w, float win_h);

IVY_INLINE bool Ivy_BatchText_WouldOverflow(const struct IvyBatchText *batch, u32 max_len)
{
    return batch->count + IVY_BATCH_TEXT_VERTS(max_len) > batch->capacity;
}

IVY_INLINE u32 Ivy_BatchText_Available(const struct IvyBatchText *batch)
{
    return (batch->capacity - batch->count) / IVY_BATCH_VERTS_PER_QUAD;
}

#ifdef __cplusplus
}
#endif

#endif