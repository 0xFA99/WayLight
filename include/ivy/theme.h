#ifndef IVY_THEME_H
#define IVY_THEME_H

#include "ivy/types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    IVY_COLOR_BACKGROUND,
    IVY_COLOR_TEXT_PRIMARY,

    IVY_COLOR_BUTTON_NORMAL,
    IVY_COLOR_BUTTON_HOVER,
    IVY_COLOR_BUTTON_PRESSED,
    IVY_COLOR_BUTTON_FOCUS,
    IVY_COLOR_BUTTON_DISABLE,

    IVY_COLOR_MAX
} IvyColorID;

typedef enum {
    IVY_THEME_DARK = 0,
    IVY_THEME_LIGHT,
} IvyThemeType;

struct IvyTheme {
    u32 color[IVY_COLOR_MAX];
};

void Ivy_Theme_Set(IvyThemeType type);
u32 Ivy_Theme_GetColor(IvyColorID id);

#ifdef __cplusplus
}
#endif

#endif