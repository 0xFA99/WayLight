#ifndef IVY_LAYOUT_LAYOUT_H
#define IVY_LAYOUT_LAYOUT_H

#include "ivy/fwd.h"
#include "ivy/types.h"
#include "ivy/math.h"
#include "ivy/components/base.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    IVY_LAYOUT_ITEM_COMPONENT,
    IVY_LAYOUT_ITEM_LAYOUT
} IvyLayoutItemType;

typedef enum {
    IVY_LAYOUT_HORIZONTAL,
    IVY_LAYOUT_VERTICAL
} IvyLayoutOrientation;

typedef struct {
    IvyLayoutItemType type;
    union {
        IvyComponentBase *component;
        IvyLayout        *layout;
    };
    int   stretch;
    u32   alignment;
    float min_width;
    float min_height;
    float max_width;
    float max_height;

    float cached_width;
    float cached_height;
} IvyLayoutItem;

struct IvyLayout {
    IvyLayoutOrientation orientation;
    IvyRectangle         rect;
    IvyRectangle         inner_rect;

    IvyLayoutItem       *items;
    u32                  count;
    u32                  capacity;

    float                spacing;
    float                padding_left;
    float                padding_right;
    float                padding_top;
    float                padding_bottom;

    float                cached_min_width;
    float                cached_min_height;
    float                cached_total_weight;
    float                cached_total_spacing;

    bool                 cache_dirty;
    bool                 needs_update;

    IvyLayout           *parent;
};

IvyLayout *Ivy_Layout_Create(IvyArenaLinear *arena, IvyLayoutOrientation orientation);
void       Ivy_Layout_Destroy(IvyLayout *layout);
void       Ivy_Layout_AddComponent(IvyLayout *restrict layout, IvyArenaLinear *restrict arena, IvyComponentBase *restrict component, int stretch, u32 alignment);
void       Ivy_Layout_AddNestedLayout(IvyLayout *restrict layout, IvyArenaLinear *restrict arena, IvyLayout *restrict nested, int stretch);
void       Ivy_Layout_RemoveItem(IvyLayout *layout, u32 index);
void       Ivy_Layout_Clear(IvyLayout *layout);

void       Ivy_Layout_SetMargins(IvyLayout *layout, float left, float top, float right, float bottom);
void       Ivy_Layout_SetSpacing(IvyLayout *layout, float spacing);
void       Ivy_Layout_SetItemMinSize(IvyLayout *layout, struct IvyComponentBase *component, float min_w, float min_h);

void       Ivy_Layout_UpdateGeometry(IvyLayout *layout, IvyRectangle bounds);
void       Ivy_Layout_MarkDirty(IvyLayout *layout);

float      Ivy_Layout_GetMinWidth(IvyLayout *layout);
float      Ivy_Layout_GetMinHeight(IvyLayout *layout);
u32        Ivy_Layout_GetItemCount(IvyLayout *layout);
IvyLayoutItem* Ivy_Layout_GetItem(IvyLayout *layout, u32 index);

void       Ivy_Layout_DebugPrint(IvyLayout *layout, int depth);

#ifdef __cplusplus
}
#endif

#endif