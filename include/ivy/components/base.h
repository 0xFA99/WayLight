#ifndef IVY_COMPONENT_BASE_H
#define IVY_COMPONENT_BASE_H

#include "ivy/fwd.h"
#include "ivy/types.h"
#include "ivy/math.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

struct IvyComponentBase {
    IvyRectangle    rect;
    bool            is_visible;
    u32             vertex_id;
};

#ifdef __cplusplus
}
#endif

#endif