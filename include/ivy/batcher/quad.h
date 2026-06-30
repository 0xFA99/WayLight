#ifndef IVY_BATCHER_QUAD_H
#define IVY_BATCHER_QUAD_H

#include "ivy/fwd.h"
#include "ivy/math.h"

#ifdef __cplusplus
extern "C" {
#endif

struct IvyBatchQuad {
    IvyQuad *vertices;
    u32 capacity;
    u32 count;

    u32 vao, vbo;

    u32 dirty_start;
    u32 dirty_end;
};

void Ivy_BatchQuad_Init(IvyBatchQuad *restrict batch, void *restrict arena, u32 max);
void Ivy_BatchQuad_GpuInit(IvyBatchQuad *batch);
void Ivy_BatchQuad_ResetRange(IvyBatchQuad *batch);

u32  Ivy_BatchQuad_Push(IvyBatchQuad *batch, IvyRectangle rect, float u, float v, float radius, u32 color);
void Ivy_BatchQuad_Update(IvyBatchQuad *batch, u32 id, IvyRectangle rect, float u, float v, float radius, u32 color);
void Ivy_BatchQuad_GpuFlush(IvyBatchQuad *batch);
void Ivy_BatchQuad_GpuDraw(const IvyBatchQuad *batch);

#ifdef __cplusplus
}
#endif

#endif