#include <stdio.h>
#include "ivy_types.h"
#include "ivy_window.h"
#include "ivy_renderer.h"

int main(void)
{
    struct AppState state = {
        .width = 640,
        .height = 480,
        .running = true
    };

    if (!Ivy_Window_Init(&state, 640, 480, "WayLight")) {
        fprintf(stderr, "Failed init Window / EGL.\n");
        return 1;
    }

    if (!Ivy_Renderer_Init(&state)) {
        fprintf(stderr, "Failed init Renderer.\n");
        Ivy_Window_Cleanup(&state);
        return 1;
    }

    Ivy_Window_PollEvents(&state);

    Ivy_Renderer_Cleanup(&state);
    Ivy_Window_Cleanup(&state);

    return 0;
}
