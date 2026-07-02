#include "ivy/layout/layout.h"
#include "ivy/arena/linear.h"
#include <string.h>
#include <stdio.h>

static void IvyLayout_ComputeCache(IvyLayout *layout);
static void IvyLayout_SetDirty(IvyLayout *layout);

static void IvyLayout_EnsureCapacity(IvyLayout *layout, IvyArenaLinear *arena)
{
    if (layout->count < layout->capacity) return;

    const u32 newCap = (layout->capacity == 0) ? 8 : layout->capacity * 2;

    IvyLayoutItem *newItems = Ivy_Arena_LinearAllocZero(arena, newCap * sizeof(IvyLayoutItem));

    if (layout->items && layout->count > 0) {
        memcpy(newItems, layout->items, layout->count * sizeof(IvyLayoutItem));
    }

    layout->items = newItems;
    layout->capacity = newCap;
}

static void IvyLayout_ComputeCache(IvyLayout *layout)
{
    if (!layout->cache_dirty) return;

    if (layout->count == 0) {
        layout->cached_min_width = 0.0f;
        layout->cached_min_height = 0.0f;
        layout->cached_total_weight = 0.0f;
        layout->cached_total_spacing = 0.0f;
        layout->cache_dirty = false;
        return;
    }

    float minWidth    = 0.0f;
    float minHeight   = 0.0f;
    float totalWeight = 0.0f;

    if (layout->orientation == IVY_LAYOUT_HORIZONTAL) {
        minWidth = layout->padding_left + layout->padding_right;
        float max_child_height = 0.0f;

        for (u32 i = 0; i < layout->count; ++i) {
            IvyLayoutItem *item = &layout->items[i];

            if (item->type == IVY_LAYOUT_ITEM_LAYOUT) {
                IvyLayout_ComputeCache(item->layout);
                item->min_width = item->layout->cached_min_width;
                item->min_height = item->layout->cached_min_height;
            }

            minWidth += item->min_width;
            max_child_height = Ivy_Math_MaxF(max_child_height, item->min_height);
            totalWeight += (float)item->stretch;

            if (i < layout->count - 1) {
                minWidth += layout->spacing;
            }
        }

        minHeight = layout->padding_top + layout->padding_bottom + max_child_height;
        layout->cached_total_spacing = (float)(layout->count - 1) * layout->spacing;

    } else { // IVY_LAYOUT_VERTICAL
        minHeight = layout->padding_top + layout->padding_bottom;
        float max_child_width = 0.0f;

        for (u32 i = 0; i < layout->count; ++i) {
            IvyLayoutItem *item = &layout->items[i];

            if (item->type == IVY_LAYOUT_ITEM_LAYOUT) {
                IvyLayout_ComputeCache(item->layout);
                item->min_width = item->layout->cached_min_width;
                item->min_height = item->layout->cached_min_height;
            }

            minHeight += item->min_height;
            max_child_width = Ivy_Math_MaxF(max_child_width, item->min_width);
            totalWeight += (float)item->stretch;

            if (i < layout->count - 1) {
                minHeight += layout->spacing;
            }
        }

        minWidth = layout->padding_left + layout->padding_right + max_child_width;
        layout->cached_total_spacing = (float)(layout->count - 1) * layout->spacing;
    }

    layout->cached_min_width = minWidth;
    layout->cached_min_height = minHeight;
    layout->cached_total_weight = totalWeight;
    layout->cache_dirty = false;
}

static void IvyLayout_SetDirty(IvyLayout *layout)
{
    if (!layout) return;

    layout->cache_dirty = true;
    layout->needs_update = true;

    if (layout->parent) {
        IvyLayout_SetDirty(layout->parent);
    }
}

void Ivy_Layout_MarkDirty(IvyLayout *layout)
{
    if (!layout) return;

    IvyLayout_SetDirty(layout);
}

IvyLayout *Ivy_Layout_Create(IvyArenaLinear *arena, const IvyLayoutOrientation orientation)
{
    IVY_ASSERT(arena != NULL, "[Layout] Create with NULL arena.");

    IvyLayout *layout       = Ivy_Arena_LinearAllocZero(arena, sizeof(IvyLayout));

    layout->orientation     = orientation;
    layout->spacing         = 5.0f;
    layout->padding_left    = 0.0f;
    layout->padding_right   = 0.0f;
    layout->padding_top     = 0.0f;
    layout->padding_bottom  = 0.0f;

    layout->capacity = 8;
    layout->items = (IvyLayoutItem *)Ivy_Arena_LinearAllocZero(arena, layout->capacity * sizeof(IvyLayoutItem));

    layout->cache_dirty     = true;
    layout->needs_update    = true;
    layout->parent          = NULL;

    return layout;
}

void Ivy_Layout_Destroy(IvyLayout *layout)
{
    if (layout) {
        layout->items    = NULL;
        layout->count    = 0;
        layout->capacity = 0;
    }
}

void Ivy_Layout_AddComponent(IvyLayout *restrict layout, IvyArenaLinear *restrict arena, IvyComponentBase *restrict component, const int stretch, const u32 alignment)
{
    IVY_ASSERT(layout != NULL, "[Layout] AddComponent with NULL layout.");
    IVY_ASSERT(component != NULL, "[Layout] AddComponent with NULL component.");

    IvyLayout_EnsureCapacity(layout, arena);

    const float min_w = component->rect.size.width;
    const float min_h = component->rect.size.height;

    layout->items[layout->count++] = (IvyLayoutItem) {
        .type           = IVY_LAYOUT_ITEM_COMPONENT,
        .component      = component,
        .stretch        = stretch,
        .alignment      = alignment,
        .min_width      = min_w,
        .min_height     = min_h,
        .max_width      = 0.0f,
        .max_height     = 0.0f,
        .cached_width   = 0.0f,
        .cached_height  = 0.0f
    };

    Ivy_Layout_MarkDirty(layout);
}

void Ivy_Layout_AddNestedLayout(IvyLayout *restrict layout, IvyArenaLinear *restrict arena, IvyLayout *restrict nested, const int stretch)
{
    IVY_ASSERT(layout != NULL, "[Layout] AddNestedLayout with NULL layout.");
    IVY_ASSERT(nested != NULL, "[Layout] AddNestedLayout with NULL nested layout.");

    IvyLayout_EnsureCapacity(layout, arena);

    nested->parent = layout;

    layout->items[layout->count++] = (IvyLayoutItem) {
        .type           = IVY_LAYOUT_ITEM_LAYOUT,
        .layout         = nested,
        .stretch        = stretch,
        .alignment      = IVY_ALIGN_NONE,
        .min_width      = 0.0f,
        .min_height     = 0.0f,
        .max_width      = 0.0f,
        .max_height     = 0.0f,
        .cached_width   = 0.0f,
        .cached_height  = 0.0f
    };

    Ivy_Layout_MarkDirty(layout);
}

void Ivy_Layout_RemoveItem(IvyLayout *layout, const u32 index)
{
    IVY_ASSERT(layout != NULL, "[Layout] RemoveItem with NULL layout.");
    IVY_ASSERT(index < layout->count, "[Layout] RemoveItem index out of bounds.");

    if (index >= layout->count) return;

    if (layout->items[index].type == IVY_LAYOUT_ITEM_LAYOUT) {
        IvyLayout *nested = layout->items[index].layout;
        if (nested) {
            nested->parent = NULL;
        }
    }

    if (index < layout->count - 1) {
        memmove(&layout->items[index], &layout->items[index + 1],
                (layout->count - index - 1) * sizeof(IvyLayoutItem));
    }

    layout->count--;
    Ivy_Layout_MarkDirty(layout);
}

void Ivy_Layout_Clear(IvyLayout *layout)
{
    IVY_ASSERT(layout != NULL, "[Layout] Clear with NULL layout.");

    for (u32 i = 0; i < layout->count; ++i) {
        if (layout->items[i].type == IVY_LAYOUT_ITEM_LAYOUT) {
            IvyLayout *nested = layout->items[i].layout;
            if (nested) {
                nested->parent = NULL;
            }
        }
    }

    layout->count = 0;
    Ivy_Layout_MarkDirty(layout);
}

void Ivy_Layout_SetMargins(IvyLayout *layout, const float left, const float top, const float right, const float bottom)
{
    IVY_ASSERT(layout != NULL, "[Layout] SetContentsMargins with NULL layout.");

    layout->padding_left    = left;
    layout->padding_top     = top;
    layout->padding_right   = right;
    layout->padding_bottom  = bottom;

    Ivy_Layout_MarkDirty(layout);
}

void Ivy_Layout_SetSpacing(IvyLayout *layout, const float spacing)
{
    IVY_ASSERT(layout != NULL, "[Layout] SetSpacing with NULL layout.");

    layout->spacing = spacing;

    Ivy_Layout_MarkDirty(layout);
}

void Ivy_Layout_SetItemMinSize(IvyLayout *layout, struct IvyComponentBase *component, float min_w, float min_h)
{
    IVY_ASSERT(layout != NULL, "[Layout] SetItemMinSize with NULL layout.");
    IVY_ASSERT(component != NULL, "[Layout] SetItemMinSize with NULL component.");

    for (u32 i = 0; i < layout->count; ++i) {
        if (layout->items[i].type == IVY_LAYOUT_ITEM_COMPONENT && layout->items[i].component == component) {
            layout->items[i].min_width = min_w;
            layout->items[i].min_height = min_h;
            Ivy_Layout_MarkDirty(layout);
            break;
        }
    }
}

float Ivy_Layout_GetMinWidth(IvyLayout *layout)
{
    IVY_ASSERT(layout != NULL, "[Layout] GetMinWidth with NULL layout.");

    IvyLayout_ComputeCache(layout);

    return layout->cached_min_width;
}

float Ivy_Layout_GetMinHeight(IvyLayout *layout)
{
    IVY_ASSERT(layout != NULL, "[Layout] GetMinHeight with NULL layout.");

    IvyLayout_ComputeCache(layout);

    return layout->cached_min_height;
}

u32 Ivy_Layout_GetItemCount(IvyLayout *layout)
{
    IVY_ASSERT(layout != NULL, "[Layout] GetItemCount with NULL layout.");

    return layout->count;
}

IvyLayoutItem* Ivy_Layout_GetItem(IvyLayout *layout, const u32 index)
{
    IVY_ASSERT(layout != NULL, "[Layout] GetItem with NULL layout.");
    IVY_ASSERT(index < layout->count, "[Layout] GetItem index out of bounds.");

    return &layout->items[index];
}

void Ivy_Layout_UpdateGeometry(IvyLayout *layout, const IvyRectangle bounds)
{
    IVY_ASSERT(layout != NULL, "[Layout] UpdateGeometry with NULL layout.");

    if (!layout->needs_update &&
        layout->rect.position.x == bounds.position.x &&
        layout->rect.position.y == bounds.position.y &&
        layout->rect.size.width == bounds.size.width &&
        layout->rect.size.height == bounds.size.height) {
        return;
    }

    layout->rect = bounds;
    layout->needs_update = false;

    IvyLayout_ComputeCache(layout);

    if (layout->count == 0) return;

    layout->inner_rect = (IvyRectangle) {
        .position = {
            bounds.position.x + layout->padding_left,
            bounds.position.y + layout->padding_top
        },
        .size = {
            bounds.size.width - layout->padding_left - layout->padding_right,
            bounds.size.height - layout->padding_top - layout->padding_bottom
        }
    };

    const float innerWidth = layout->inner_rect.size.width;
    const float innerHeight = layout->inner_rect.size.height;

    // HORIZONTAL LAYOUT
    if (layout->orientation == IVY_LAYOUT_HORIZONTAL) {
        float total_min_width = layout->cached_min_width - layout->padding_left - layout->padding_right;
        float total_spacing = layout->cached_total_spacing;
        float total_stretch = layout->cached_total_weight;

        float remaining_width = innerWidth - total_min_width - total_spacing;
        if (remaining_width < 0.0f) remaining_width = 0.0f;

        float current_x = layout->inner_rect.position.x;
        float y_start = layout->inner_rect.position.y;

        float stretch_ratio = 0.0f;
        if (total_stretch > 0.0f) {
            stretch_ratio = 1.0f / total_stretch;
        }

        for (u32 i = 0; i < layout->count; ++i) {
            IvyLayoutItem *item = &layout->items[i];

            float item_width = item->min_width;

            if (total_stretch > 0.0f && item->stretch > 0) {
                item_width += ((float)item->stretch * stretch_ratio) * remaining_width;
            }

            if (item->max_width > 0.0f && item_width > item->max_width) {
                item_width = item->max_width;
            }

            item->cached_width = item_width;
            item->cached_height = innerHeight;

            // Apply Alignment
            float child_w = item_width;
            float child_h = innerHeight;
            float child_x = current_x;
            float child_y = y_start;

            if (item->alignment != IVY_ALIGN_NONE) {
                // Horizontal Alignment
                if (item->alignment & IVY_ALIGN_LEFT) {
                    child_w = item->min_width;
                    child_x = current_x;
                }
                else if (item->alignment & IVY_ALIGN_RIGHT) {
                    child_w = item->min_width;
                    child_x = current_x + item_width - item->min_width;
                }
                else if (item->alignment & IVY_ALIGN_HCENTER) {
                    child_w = item->min_width;
                    child_x = current_x + (item_width - item->min_width) * 0.5f;
                }

                // Vertical Alignment
                if (item->alignment & IVY_ALIGN_TOP) {
                    child_h = item->min_height;
                    child_y = y_start;
                }
                else if (item->alignment & IVY_ALIGN_BOTTOM) {
                    child_h = item->min_height;
                    child_y = y_start + innerHeight - item->min_height;
                }
                else if (item->alignment & IVY_ALIGN_VCENTER) {
                    child_h = item->min_height;
                    child_y = y_start + (innerHeight - item->min_height) * 0.5f;
                }
            }

            const IvyRectangle itemRect = { child_x, child_y, child_w, child_h };

            if (item->type == IVY_LAYOUT_ITEM_COMPONENT) {
                item->component->rect = itemRect;
            } else {
                Ivy_Layout_UpdateGeometry(item->layout, itemRect);
            }

            current_x += item_width + layout->spacing;
        }
    }

    // VERTICAL LAYOUT
    else {
        const float total_min_height = layout->cached_min_height - layout->padding_top - layout->padding_bottom;
        const float totalSpacing = layout->cached_total_spacing;
        const float totalStretch = layout->cached_total_weight;

        float remaining_height = innerHeight - total_min_height - totalSpacing;
        if (remaining_height < 0.0f) remaining_height = 0.0f;

        float xStart = layout->inner_rect.position.x;
        float currentY = layout->inner_rect.position.y;

        float stretch_ratio = 0.0f;
        if (totalStretch > 0.0f) {
            stretch_ratio = 1.0f / totalStretch;
        }

        for (u32 i = 0; i < layout->count; ++i) {
            IvyLayoutItem *item = &layout->items[i];

            float itemHeight = item->min_height;

            if (totalStretch > 0.0f && item->stretch > 0) {
                itemHeight += ((float)item->stretch * stretch_ratio) * remaining_height;
            }

            if (item->max_height > 0.0f && itemHeight > item->max_height) {
                itemHeight = item->max_height;
            }

            item->cached_width = innerWidth;
            item->cached_height = itemHeight;

            // Apply Alignment
            float childX      = xStart;
            float childY      = currentY;
            float childWidth  = innerWidth;
            float childHeight = itemHeight;

            if (item->alignment != IVY_ALIGN_NONE)
            {
                // Horizontal Alignment
                if (item->alignment & IVY_ALIGN_LEFT) {
                    childWidth = item->min_width;
                    childX = xStart;
                }
                else if (item->alignment & IVY_ALIGN_RIGHT) {
                    childWidth = item->min_width;
                    childX = xStart + innerWidth - item->min_width;
                }
                else if (item->alignment & IVY_ALIGN_HCENTER) {
                    childWidth = item->min_width;
                    childX = xStart + (innerWidth - item->min_width) * 0.5f;
                }

                // Vertical Alignment
                if (item->alignment & IVY_ALIGN_TOP) {
                    childHeight = item->min_height;
                    childY = currentY;
                }
                else if (item->alignment & IVY_ALIGN_BOTTOM) {
                    childHeight = item->min_height;
                    childY = currentY + itemHeight - item->min_height;
                }
                else if (item->alignment & IVY_ALIGN_VCENTER) {
                    childHeight = item->min_height;
                    childY = currentY + (itemHeight - item->min_height) * 0.5f;
                }
            }

            const IvyRectangle itemRect = { childX, childY, childWidth, childHeight };

            if (item->type == IVY_LAYOUT_ITEM_COMPONENT) {
                item->component->rect = itemRect;
            } else {
                Ivy_Layout_UpdateGeometry(item->layout, itemRect);
            }

            currentY += itemHeight + layout->spacing;
        }
    }
}

void Ivy_Layout_DebugPrint(IvyLayout *layout, const int depth)
{
    if (!layout) return;

#ifdef IVY_DEBUG
    char indent[64];

    for (int i = 0; i < depth && i < 63; ++i) {
        indent[i] = ' ';
        indent[i+1] = ' ';
    }

    indent[depth * 2] = '\0';

    printf("%sLayout: %s\n", indent, layout->orientation == IVY_LAYOUT_HORIZONTAL ? "HORIZONTAL" : "VERTICAL");
    printf("%s  Count: %d, Capacity: %d\n", indent, layout->count, layout->capacity);
    printf("%s  Min Size: %.2f x %.2f\n", indent, layout->cached_min_width, layout->cached_min_height);
    printf("%s  Rect: (%.2f, %.2f) %.2f x %.2f\n", indent, layout->rect.position.x, layout->rect.position.y, layout->rect.size.width, layout->rect.size.height);

    for (u32 i = 0; i < layout->count; ++i)
    {
        IvyLayoutItem *item = &layout->items[i];
        printf("%s  Item[%d]: stretch=%d, min=(%.2f,%.2f), type=", indent, i, item->stretch, item->min_width, item->min_height);

        if (item->type == IVY_LAYOUT_ITEM_COMPONENT) {
            printf("COMPONENT\n");
        } else {
            printf("LAYOUT\n");
            Ivy_Layout_DebugPrint(item->layout, depth + 1);
        }
    }
#endif
}