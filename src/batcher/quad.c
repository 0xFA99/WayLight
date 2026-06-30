#include "ivy/batcher/types.h"
#include "ivy/batcher/quad.h"
#include "ivy/arena/linear.h"

#include <GLES3/gl3.h>
#include <stddef.h>

static void IvyBatchQuad_WriteVertices(IvyQuad *destination, const IvyQuad quad)
{
    destination[0] = (IvyQuad){
        .rect = {
            .position = { quad.rect.position.x, quad.rect.position.y },
            .size     = { quad.rect.size.width, quad.rect.size.height }
        },
        .color  = quad.color,
        .u      = quad.u,
        .v      = quad.v,
        .radius = quad.radius
    };
}

void Ivy_BatchQuad_Init(IvyBatchQuad *restrict batch, void *restrict arena, const u32 max)
{
    batch->capacity = max;
    batch->count    = 0;

    batch->vertices = Ivy_Arena_LinearAlloc(arena, batch->capacity * sizeof(IvyQuad));

    Ivy_BatchQuad_ResetRange(batch);
}

void Ivy_BatchQuad_GpuInit(IvyBatchQuad *batch)
{
    glGenVertexArrays(1, &batch->vao);
    glBindVertexArray(batch->vao);

    glGenBuffers(1, &batch->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, batch->vbo);

    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(batch->capacity * sizeof(IvyQuad)), NULL, GL_DYNAMIC_DRAW);

    // Attribute 0: position (x, y)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (const void *)offsetof(IvyQuad, rect.position));
    glVertexAttribDivisor(0, 1);

    // Attribute 1: size (width, height)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (const void *)offsetof(IvyQuad, rect.size));
    glVertexAttribDivisor(1, 1);

    // Attribute 2: color (RGBA)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(IvyQuad), (const void *)offsetof(IvyQuad, color));
    glVertexAttribDivisor(2, 1);

    // Attribute 3: UV (u, v)
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (const void *)offsetof(IvyQuad, u));
    glVertexAttribDivisor(3, 1);

    // Attribute 4: radius
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (const void *)offsetof(IvyQuad, radius));
    glVertexAttribDivisor(4, 1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Ivy_BatchQuad_ResetRange(IvyBatchQuad *batch)
{
    batch->dirty_start = IVY_BATCH_INVALID_ID;
    batch->dirty_end   = 0;
}

u32 Ivy_BatchQuad_Push(IvyBatchQuad *batch, IvyRectangle rect, float u, float v, float radius, u32 color)
{
    if (batch->count >= batch->capacity) return IVY_BATCH_INVALID_ID;

    u32 id = batch->count;
    batch->count++;

    Ivy_BatchQuad_Update(batch, id, rect, u, v, radius, color);

    return id;
}

void Ivy_BatchQuad_Update(IvyBatchQuad *batch, u32 id, IvyRectangle rect, float u, float v, float radius, u32 color)
{
    if (id == IVY_BATCH_INVALID_ID || id >= batch->count) return;

    IvyQuad quad = {
        .rect   = rect,
        .color  = color,
        .u      = u,
        .v      = v,
        .radius = radius
    };

    IvyBatchQuad_WriteVertices(&batch->vertices[id], quad);

    u32 slot_start = id;
    u32 slot_end   = id + 1;

    if (slot_start < batch->dirty_start) batch->dirty_start = slot_start;
    if (slot_end > batch->dirty_end)     batch->dirty_end   = slot_end;
}

void Ivy_BatchQuad_GpuFlush(IvyBatchQuad *batch)
{
    if (batch->dirty_start == 0xFFFFFFFFu) return;

    u32 quads = batch->dirty_end - batch->dirty_start;

    glBindBuffer(GL_ARRAY_BUFFER, batch->vbo);

    glBufferSubData(GL_ARRAY_BUFFER,
        (GLintptr)(batch->dirty_start * sizeof(IvyQuad)),
        (GLsizeiptr)(quads * sizeof(IvyQuad)),
        &batch->vertices[batch->dirty_start]);

    glBindBuffer(GL_ARRAY_BUFFER, 0);

    Ivy_BatchQuad_ResetRange(batch);
}

void Ivy_BatchQuad_GpuDraw(const IvyBatchQuad *batch)
{
    if (batch->count == 0) return;

    glBindVertexArray(batch->vao);

    glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0, (GLsizei)batch->count);

    glBindVertexArray(0);
}
