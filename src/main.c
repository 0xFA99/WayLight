#include "ivy/wayland/core.h"

int main(void)
{
    IvyWaylandCore core = {0};

    Ivy_Wayland_CoreInit(&core);
    Ivy_Wayland_CorePollEvents(&core);
    Ivy_Wayland_CoreCleanup(&core);

    return 0;
}
