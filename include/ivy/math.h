#ifndef IVY_MATH_H
#define IVY_MATH_H

#include "ivy/fwd.h"
#include "ivy/types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct IvyVertex2 {
    float x;
    float y;
};

struct IvySize {
    float width;
    float height;
};

struct IvyRectangle {
    IvyVertex2 position;
    IvySize size;
};

struct IvyQuad {
    IvyRectangle rect;
    u32 color;
    float u, v;
    float radius;
};
IVY_ASSERT_STATIC(sizeof(IvyQuad) == 32, "[WARNING] IvyQuad size must be 32 bytes!");

IVY_INLINE float Ivy_Math_MaxF(const float a, const float b)
{
    return (a > b) ? a : b;
}

#ifdef __cplusplus
}
#endif

#endif /* IVY_MATH_H */