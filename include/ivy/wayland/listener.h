#ifndef IVY_WAYLAND_LISTENER_H
#define IVY_WAYLAND_LISTENER_H

#include <wayland-client-protocol.h>

#ifdef __cplusplus
extern "C" {
#endif

void Ivy_Wayland_RegistryListener(struct wl_registry *registry, void *data);
void Ivy_Wayland_SeatListener(const struct wl_seat *seat, void *data);

#ifdef __cplusplus
}
#endif

#endif