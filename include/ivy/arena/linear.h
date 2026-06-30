#ifndef IVY_ARENA_LINEAR_H
#define IVY_ARENA_LINEAR_H

#include "ivy/fwd.h"
#include "ivy/arena/types.h"

#include <string.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

struct IvyArenaLinear {
    u8    *buffer;      // 8
    usize  capacity;    // 8
    usize  offset;      // 8
    bool   owned;       // 1
    u8     padding[7];  // 7
};                      // 32
IVY_ASSERT_STATIC(sizeof(IvyArenaLinear) == 32, "[Arena] IvyArenaLinear must be 32 bytes.");

struct IvyArenaLinearSnapshot {
    usize offset;       // 8
};
IVY_ASSERT_STATIC(sizeof(IvyArenaLinearSnapshot) == 8, "[Arena] IvyArenaLinearSnapshot must be 8 bytes.");

void Ivy_Arena_LinearInit(IvyArenaLinear *arena, usize capacity);
void Ivy_Arena_LinearInitStatic(IvyArenaLinear *restrict arena, void *restrict buffer, usize size);
void Ivy_Arena_LinearDestroy(IvyArenaLinear *arena);
void Ivy_Arena_LinearReset(IvyArenaLinear *arena);

IvyArenaLinearSnapshot Ivy_Arena_LinearGetSnapshot(const IvyArenaLinear *arena);
void Ivy_Arena_LinearRestore(IvyArenaLinear *arena, IvyArenaLinearSnapshot snap);

IVY_INLINE usize Ivy_Arena_LinearAvailable(const IvyArenaLinear *arena)
{
    return arena->capacity - arena->offset;
}

IVY_INLINE void *Ivy_Arena_LinearAllocAlign(IvyArenaLinear *arena, const usize size, const usize align)
{
    IVY_ASSERT(arena != NULL, "[Arena] Instance is NULL.");
    if (IVY_UNLIKELY(size == 0)) return NULL;

    const usize aligned = Ivy_Arena_AlignForward(arena->offset, align);
    if (IVY_UNLIKELY(aligned + size > arena->capacity)) {
        IVY_ASSERT(false, "[Arena] OOM — requested %zu, available %zu.", size, arena->capacity - aligned);
        return NULL;
    }

    void *ptr = arena->buffer + aligned;
    arena->offset = aligned + size;
    return ptr;
}

IVY_INLINE void *Ivy_Arena_LinearAlloc(IvyArenaLinear *arena, const usize size)
{
    return Ivy_Arena_LinearAllocAlign(arena, size, LINEAR_DEFAULT_ALIGNMENT);
}

IVY_INLINE void *Ivy_Arena_LinearAllocZero(IvyArenaLinear *arena, const usize size)
{
    void *ptr = Ivy_Arena_LinearAlloc(arena, size);
    if (IVY_LIKELY(ptr)) memset(ptr, 0, size);
    return ptr;
}

IVY_INLINE void Ivy_Arena_LinearDebugPrint(const IvyArenaLinear *restrict arena, const char *restrict label)
{
#ifdef IVY_DEBUG
    fprintf(stderr, "[Arena] %s | %zu / %zu B (%.1f%%) | free: %zu B\n",
            label ? label : "?",
            arena->offset, arena->capacity,
            (float)arena->offset / (float)arena->capacity * 100.0f,
            arena->capacity - arena->offset);
#else
    (void)arena; (void)label;
#endif
}

#ifdef __cplusplus
}
#endif

#endif
