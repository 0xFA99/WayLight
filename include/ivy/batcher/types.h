#ifndef IVY_BATCHER_TYPES_H
#define IVY_BATCHER_TYPES_H

#include "ivy/types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IVY_BATCH_VERTS_PER_QUAD      6u
#define IVY_BATCH_INVALID_ID          0xFFFFFFFFu

#define IVY_BATCH_TEXT_VERTS(max_len) ((max_len) * IVY_BATCH_VERTS_PER_QUAD)

#define IVY_BATCH_FONT_ATLAS_W        512
#define IVY_BATCH_FONT_ATLAS_H        512
#define IVY_BATCH_FONT_FIRST_CHAR     32
#define IVY_BATCH_FONT_CHAR_COUNT     96

#ifdef __cplusplus
}
#endif

#endif