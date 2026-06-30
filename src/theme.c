#include "ivy/fwd.h"
#include "ivy/theme.h"

static const IvyTheme IVY_THEME[] = {
    {   // DARK
        .color = {
            [IVY_COLOR_BACKGROUND]      = 0xFF2E1E1E, // #1E1E2E
            [IVY_COLOR_TEXT_PRIMARY]    = 0xFFF4D6CD, // #CDD6F4
            [IVY_COLOR_BUTTON_NORMAL]   = 0xFF443231, // #313244
            [IVY_COLOR_BUTTON_HOVER]    = 0xFF5A4745, // #45475A
            [IVY_COLOR_BUTTON_PRESSED]  = 0xFF705B58, // #585B70
            [IVY_COLOR_BUTTON_FOCUS]    = 0xFFF7A6CB, // #CBA6F7
            [IVY_COLOR_BUTTON_DISABLE]  = 0xFF251818, // #181825
        }
    },
    {   // LIGHT
        .color = {
            [IVY_COLOR_BACKGROUND]      = 0xFFF5F1EF, // #EFF1F5
            [IVY_COLOR_TEXT_PRIMARY]    = 0xFF694F4C, // #4C4F69
            [IVY_COLOR_BUTTON_NORMAL]   = 0xFFEFE9E6, // #E6E9EF
            [IVY_COLOR_BUTTON_HOVER]    = 0xFFDAD0CC, // #CCD0DA
            [IVY_COLOR_BUTTON_PRESSED]  = 0xFFCCC0BC, // #BCC0CC
            [IVY_COLOR_BUTTON_FOCUS]    = 0xFFF5661E, // #1E66F5
            [IVY_COLOR_BUTTON_DISABLE]  = 0xFFE8E0DC, // #DCE0E8
        }
    }
};

static const IvyTheme *IVY_CURRENT_THEME = &IVY_THEME[IVY_THEME_DARK];

void Ivy_Theme_Set(const IvyThemeType type)
{
    IVY_CURRENT_THEME = &IVY_THEME[type];
}

u32 Ivy_Theme_GetColor(const IvyColorID id)
{
    return IVY_CURRENT_THEME->color[id];
}