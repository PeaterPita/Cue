#include "src/cue.h"
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include <stdint.h>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>

////////////////////////////////
//                            //
// Standard registry listener //
//                            //
////////////////////////////////
static void registry_global(void *data, struct wl_registry *registry,
                            uint32_t name, const char *interface,
                            uint32_t version) {
  state *state = data;

  if (strcmp(interface, wl_compositor_interface.name) == 0) {
    printf("Binding compositor\n");
    state->compositor =
        wl_registry_bind(registry, name, &wl_compositor_interface, 4);
  } else if (strcmp(interface, wl_shm_interface.name) == 0) {
    printf("Binding shm\n");
    state->shm = wl_registry_bind(registry, name, &wl_shm_interface, 1);
  } else if (strcmp(interface, zwlr_layer_shell_v1_interface.name) == 0) {
    printf("Binding layer_shell\n");
    state->layer_shell =
        wl_registry_bind(registry, name, &zwlr_layer_shell_v1_interface, 1);
  } else {
    return;
  }
}

static void registry_global_remove() {}

static const struct wl_registry_listener registry_listener = {
    .global = registry_global,
    .global_remove = registry_global_remove,
};

///////////////////////////////
//                           //
// ZWLR Layer Shell listener //
//                           //
///////////////////////////////
static void layer_surface_configure(void *data,
                                    struct zwlr_layer_surface_v1 *layer_surface,
                                    uint32_t serial, uint32_t w, uint32_t h) {

  state *state = data;

  zwlr_layer_surface_v1_ack_configure(layer_surface, serial);

  // TODO: Render
}

static void layer_surface_closed() {}

static const struct zwlr_layer_surface_v1_listener layer_surface_listener = {
    .configure = layer_surface_configure,
    .closed = layer_surface_closed,
};

/////////////
//         //
// Helpers //
//         //
/////////////
int init_surface(state *state) {

  state->display = wl_display_connect(NULL);
  if (!state->display) {
    fprintf(stderr, "Failed to connect to the wayland display\n");
    return -1;
  }

  state->registry = wl_display_get_registry(state->display);
  if (!state->registry) {
    fprintf(stderr, "Something went wrong getting the displays registry\n");
    return -1;
  }

  wl_registry_add_listener(state->registry, &registry_listener, state);

  if (wl_display_roundtrip(state->display) < 0) {
    fprintf(stderr, "First roundtrip failed\n");
    return -1;
  }

  return 0;
}

int ensure_surface(state *state, int w, int h) {

  if (state->surface) {
    // TODO: Destroy surface
  }

  state->surface = wl_compositor_create_surface(state->compositor);
  if (!state->surface) {
    fprintf(stderr, "Wayland surface not created");
    return -1;
  }

  state->layer_surface = zwlr_layer_shell_v1_get_layer_surface(
      state->layer_shell, state->surface, NULL,
      ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY, "cue");

  if (!state->layer_surface) {
    fprintf(stderr, "Layer shell surface not created...");
    return -1;
  }

  zwlr_layer_surface_v1_set_size(state->layer_surface, w, h);
  zwlr_layer_surface_v1_set_anchor(state->layer_surface,
                                   ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
                                       ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT);

  zwlr_layer_surface_v1_add_listener(state->layer_surface,
                                     &layer_surface_listener, state);

  wl_surface_commit(state->surface);
  wl_display_flush(state->display);

  return 0;
}
