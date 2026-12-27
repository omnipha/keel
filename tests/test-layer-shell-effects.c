/*
 * Copyright (C) 2022 Purism SPC
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#include "testlib-layer-shell.h"
#include "desktop.h"
#include "input.h"
#include "seat.h"

#include <wlr/backend.h>
#include <wlr/interfaces/wlr_touch.h>
#include <wayland-client-protocol.h>

#define HEIGHT 350
#define FOLDED  50

typedef struct _DragTestSimple {
  bool found_folded;
  bool found_margin;
} DragTestSimple;


static bool
drag_test_done (DragTestSimple *drag_test)
{
  return (drag_test->found_folded == true &&
          drag_test->found_margin == true);
}

static void
drag_test_simple_handle_drag_end (void                                    *data,
                                  struct zphoc_draggable_layer_surface_v1 *drag_surface,
                                  uint32_t                                 state)
{
  DragTestSimple *drag_test = data;

  g_debug ("State: %d", state);
  if (state == ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_FOLDED)
    drag_test->found_folded = true;
}


static void
drag_test_simple_handle_dragged (void                                    *data,
                                 struct zphoc_draggable_layer_surface_v1 *drag_surface,
                                 int32_t                                  margin)
{
  DragTestSimple *drag_test = data;

  /* Just some random value mid way */
  if (ABS (margin) > HEIGHT / 2)
    drag_test->found_margin = true;
}


const struct zphoc_draggable_layer_surface_v1_listener drag_surface_listener = {
  .drag_end = drag_test_simple_handle_drag_end,
  .dragged = drag_test_simple_handle_dragged,
};


static gboolean
test_client_layer_shell_effects_drag_surface_simple (PhocTestClientGlobals *globals, gpointer data)
{
  PhocTestLayerSurface *ls_green;
  static struct zphoc_draggable_layer_surface_v1 *drag_surface;
  DragTestSimple drag_test = { 0 };

  ls_green = phoc_test_layer_surface_new (globals, 0, HEIGHT, PHOC_TEST_OPAQUE | PHOC_TEST_GREEN,
                                          ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
                                          ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
                                          ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT,
                                          HEIGHT);
  g_assert_nonnull (ls_green);
  phoc_assert_screenshot (globals, "test-layer-shell-effects-1.png");

  drag_surface = zphoc_layer_shell_effects_v1_get_draggable_layer_surface (
    globals->layer_shell_effects, ls_green->layer_surface);
  g_assert_nonnull (drag_surface);
  zphoc_draggable_layer_surface_v1_add_listener (drag_surface, &drag_surface_listener, &drag_test);
  zphoc_draggable_layer_surface_v1_set_margins (drag_surface, -(HEIGHT - FOLDED), 0);
  zphoc_draggable_layer_surface_v1_set_threshold (drag_surface, wl_fixed_from_double (0.5));
  zphoc_draggable_layer_surface_v1_set_exclusive (drag_surface, FOLDED);
  zphoc_draggable_layer_surface_v1_set_state (drag_surface,
                                              ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_FOLDED);
  wl_surface_commit (ls_green->wl_surface);
  wl_display_dispatch (globals->display);
  wl_display_roundtrip (globals->display);

  while (wl_display_dispatch (globals->display) != -1 && !drag_test_done (&drag_test)) {
    /* Main loop */
  }
  phoc_assert_screenshot (globals, "test-layer-shell-effects-2.png");

  phoc_test_layer_surface_free (ls_green);
  phoc_assert_screenshot (globals, "empty.png");

  return TRUE;
}


static gboolean
test_client_layer_shell_effects_alpha_surface_simple (PhocTestClientGlobals *globals, gpointer data)
{
  PhocTestLayerSurface *ls_green;
  static struct zphoc_alpha_layer_surface_v1 *alpha_surf;

  ls_green = phoc_test_layer_surface_new (globals, 0, HEIGHT, PHOC_TEST_OPAQUE | PHOC_TEST_GREEN,
                                          ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
                                          ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
                                          ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT,
                                          HEIGHT);
  g_assert_nonnull (ls_green);
  phoc_assert_screenshot (globals, "test-layer-shell-effects-alpha-1.png");

  alpha_surf = zphoc_layer_shell_effects_v1_get_alpha_layer_surface (
    globals->layer_shell_effects, ls_green->layer_surface);
  g_assert_nonnull (alpha_surf);
  zphoc_alpha_layer_surface_v1_set_alpha (alpha_surf, wl_fixed_from_double (0.5));
  wl_surface_commit (ls_green->wl_surface);
  wl_display_roundtrip (globals->display);

  phoc_assert_screenshot (globals, "test-layer-shell-effects-alpha-2.png");

  phoc_test_layer_surface_free (ls_green);
  phoc_assert_screenshot (globals, "empty.png");

  return TRUE;
}
#undef HEIGHT



#define HEIGHT 200
#define WIDTH 100

static gboolean
test_client_layer_shell_effects_stack_surface_simple (PhocTestClientGlobals *globals, gpointer data)
{
  PhocTestLayerSurface *ls_green, *ls_red;
  static struct zphoc_stacked_layer_surface_v1 *stacked_surf;

  ls_green = phoc_test_layer_surface_new (globals, WIDTH, HEIGHT,
                                          PHOC_TEST_OPAQUE | PHOC_TEST_GREEN,
                                          ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP, 0);
  g_assert_nonnull (ls_green);
  phoc_assert_screenshot (globals, "test-layer-shell-anchor-1.png");

  ls_red = phoc_test_layer_surface_new (globals, WIDTH * 2, HEIGHT * 2,
                                        PHOC_TEST_OPAQUE | PHOC_TEST_RED,
                                        ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM, 0);
  g_assert_nonnull (ls_red);
  phoc_assert_screenshot (globals, "test-layer-shell-anchor-2.png");

  stacked_surf = zphoc_layer_shell_effects_v1_get_stacked_layer_surface (
    globals->layer_shell_effects, ls_green->layer_surface);

  g_assert_nonnull (stacked_surf);

  zphoc_stacked_layer_surface_v1_stack_below (stacked_surf, ls_red->layer_surface);
  wl_surface_commit (ls_green->wl_surface);
  wl_display_roundtrip (globals->display);

  phoc_test_layer_surface_free (ls_green);
  phoc_test_layer_surface_free (ls_red);

  phoc_assert_screenshot (globals, "empty.png");

  return TRUE;
}


static void
test_layer_shell_effects_drag_surface_simple (void)
{
  PhocTestClientIface iface = { .client_run =  test_client_layer_shell_effects_drag_surface_simple };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, NULL);
}


static void
test_layer_shell_effects_alpha_surface_simple (void)
{
  PhocTestClientIface iface = { .client_run =  test_client_layer_shell_effects_alpha_surface_simple };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, NULL);
}


static void
test_layer_shell_effects_stack_surface_simple (void)
{
  PhocTestClientIface iface = { .client_run =  test_client_layer_shell_effects_stack_surface_simple };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, NULL);
}


static void
on_inert_test_new_layer_surface (struct wl_listener *listener, void *data)
{
  struct wlr_layer_surface_v1 *wlr_layer_surface = data;

  if (g_strcmp0 (wlr_layer_surface->namespace, "phoc-test-inert") != 0)
    return;

  wl_list_remove (&listener->link);
  wlr_layer_surface_v1_destroy (wlr_layer_surface);
}


static gboolean
test_client_layer_shell_effects_inert_server_prepare (PhocServer *server, gpointer data)
{
  PhocDesktop *desktop = phoc_server_get_desktop (server);
  struct wl_listener *listener = data;

  listener->notify = on_inert_test_new_layer_surface;
  /* Append so phoc_handle_layer_shell_surface runs first, then simulate .closed */
  wl_signal_add (&desktop->layer_shell->events.new_surface, listener);
  return TRUE;
}


static gboolean
test_client_layer_shell_effects_inert_surface (PhocTestClientGlobals *globals, gpointer data)
{
  PhocTestLayerSurface *ls_green;
  struct wl_surface *wl_inert;
  struct zwlr_layer_surface_v1 *ls_inert;
  struct zphoc_draggable_layer_surface_v1 *drag_inert;
  struct zphoc_alpha_layer_surface_v1 *alpha_inert;
  struct zphoc_stacked_layer_surface_v1 *stacked_inert;
  struct zphoc_stacked_layer_surface_v1 *stacked_green;

  ls_green = phoc_test_layer_surface_new (globals, 0, HEIGHT,
                                          PHOC_TEST_OPAQUE | PHOC_TEST_GREEN,
                                          ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
                                          ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
                                          ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT,
                                          0);
  g_assert_nonnull (ls_green);

  wl_inert = wl_compositor_create_surface (globals->compositor);
  g_assert_nonnull (wl_inert);
  ls_inert = zwlr_layer_shell_v1_get_layer_surface (globals->layer_shell,
                                                    wl_inert,
                                                    NULL,
                                                    ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY,
                                                    "phoc-test-inert");
  g_assert_nonnull (ls_inert);

  /* Queue effects in the same batch before reading the server .closed event */
  drag_inert = zphoc_layer_shell_effects_v1_get_draggable_layer_surface (
    globals->layer_shell_effects, ls_inert);
  zphoc_draggable_layer_surface_v1_set_exclusive (drag_inert, 10);

  alpha_inert = zphoc_layer_shell_effects_v1_get_alpha_layer_surface (
    globals->layer_shell_effects, ls_inert);
  zphoc_alpha_layer_surface_v1_set_alpha (alpha_inert, wl_fixed_from_double (0.5));

  stacked_inert = zphoc_layer_shell_effects_v1_get_stacked_layer_surface (
    globals->layer_shell_effects, ls_inert);

  stacked_green = zphoc_layer_shell_effects_v1_get_stacked_layer_surface (
    globals->layer_shell_effects, ls_green->layer_surface);
  zphoc_stacked_layer_surface_v1_stack_above (stacked_green, ls_inert);
  wl_surface_commit (ls_green->wl_surface);

  g_assert_cmpint (wl_display_roundtrip (globals->display), !=, -1);

  zphoc_stacked_layer_surface_v1_destroy (stacked_green);
  zphoc_stacked_layer_surface_v1_destroy (stacked_inert);
  zphoc_alpha_layer_surface_v1_destroy (alpha_inert);
  zphoc_draggable_layer_surface_v1_destroy (drag_inert);
  zwlr_layer_surface_v1_destroy (ls_inert);
  wl_surface_destroy (wl_inert);
  phoc_test_layer_surface_free (ls_green);
  wl_display_roundtrip (globals->display);

  return TRUE;
}


static void
test_layer_shell_effects_inert_surface (void)
{
  struct wl_listener listener = { 0 };
  PhocTestClientIface iface = {
    .server_prepare = test_client_layer_shell_effects_inert_server_prepare,
    .client_run = test_client_layer_shell_effects_inert_surface,
  };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, &listener);
}


#define EDGE_TOP_HEIGHT    350
#define EDGE_TOP_FOLDED    32
#define EDGE_BOTTOM_HEIGHT 350
#define EDGE_BOTTOM_FOLDED 15

static const struct wlr_touch_impl test_touch_impl = {
  .name = "test-touch",
};

typedef struct {
  struct wlr_touch   touch;
  struct wl_listener backend_destroy;
  PhocServer        *server;
} EdgeSwipeServerState;

typedef struct {
  EdgeSwipeServerState *srv;
  double                x0;
  double                y0;
  double                dx;
  double                dy;
  int                   steps;
  int32_t               touch_id;
  GMutex                lock;
  GCond                 cond;
  gboolean              done;
} EdgeTouchInvokeData;

typedef struct {
  struct wl_seat  *seat;
  struct wl_touch *touch;
  gboolean         got_down;
  gboolean         got_motion;
  gboolean         got_up;
  gboolean         got_cancel;
  struct wl_surface *down_surface;
} EdgeTouchClientState;

typedef struct {
  gboolean got_dragged;
  gboolean got_folded;
  gboolean got_unfolded;
  int32_t  last_margin;
} EdgeDragState;


static void
on_edge_server_backend_destroy (struct wl_listener *listener, void *data)
{
  EdgeSwipeServerState *state = wl_container_of (listener, state, backend_destroy);

  wl_list_remove (&state->backend_destroy.link);
  wlr_touch_finish (&state->touch);
}


static gboolean
edge_swipe_server_prepare (PhocServer *server, gpointer data)
{
  EdgeSwipeServerState *state = data;
  PhocInput *input = phoc_server_get_input (server);
  PhocSeat *seat = phoc_input_get_seat (input, PHOC_CONFIG_DEFAULT_SEAT_NAME);

  g_assert_nonnull (seat);
  state->server = server;

  wlr_touch_init (&state->touch, &test_touch_impl, "test-touch");
  phoc_seat_add_device (seat, &state->touch.base);

  state->backend_destroy.notify = on_edge_server_backend_destroy;
  wl_signal_add (&phoc_server_get_backend (server)->events.destroy,
                 &state->backend_destroy);
  return TRUE;
}


static gboolean
emit_touch_on_main (gpointer user_data)
{
  EdgeTouchInvokeData *inv = user_data;
  PhocDesktop *desktop = phoc_server_get_desktop (inv->srv->server);
  PhocOutput *output = phoc_desktop_layout_get_output (desktop, inv->x0, inv->y0);
  struct wlr_box output_box;
  uint32_t t = 100;

  g_assert_nonnull (output);
  wlr_output_layout_get_box (desktop->layout, output->wlr_output, &output_box);

  struct wlr_touch_down_event down = {
    .touch = &inv->srv->touch,
    .time_msec = t,
    .touch_id = inv->touch_id,
    .x = (inv->x0 - output_box.x) / (double)output_box.width,
    .y = (inv->y0 - output_box.y) / (double)output_box.height,
  };
  wl_signal_emit_mutable (&inv->srv->touch.events.down, &down);
  wl_signal_emit_mutable (&inv->srv->touch.events.frame, NULL);

  for (int i = 1; i <= inv->steps; i++) {
    t += 16;
    struct wlr_touch_motion_event motion = {
      .touch = &inv->srv->touch,
      .time_msec = t,
      .touch_id = inv->touch_id,
      .x = (inv->x0 + inv->dx * i / inv->steps - output_box.x) / (double)output_box.width,
      .y = (inv->y0 + inv->dy * i / inv->steps - output_box.y) / (double)output_box.height,
    };
    wl_signal_emit_mutable (&inv->srv->touch.events.motion, &motion);
    wl_signal_emit_mutable (&inv->srv->touch.events.frame, NULL);
  }

  t += 16;
  struct wlr_touch_up_event up = {
    .touch = &inv->srv->touch,
    .time_msec = t,
    .touch_id = inv->touch_id,
  };
  wl_signal_emit_mutable (&inv->srv->touch.events.up, &up);
  wl_signal_emit_mutable (&inv->srv->touch.events.frame, NULL);

  g_mutex_lock (&inv->lock);
  inv->done = TRUE;
  g_cond_signal (&inv->cond);
  g_mutex_unlock (&inv->lock);

  return G_SOURCE_REMOVE;
}


static void
run_touch_gesture (EdgeSwipeServerState *srv,
                   struct wl_display    *display,
                   double                x0,
                   double                y0,
                   double                dx,
                   double                dy,
                   int                   steps,
                   int32_t               touch_id)
{
  EdgeTouchInvokeData inv = {
    .srv = srv,
    .x0 = x0,
    .y0 = y0,
    .dx = dx,
    .dy = dy,
    .steps = steps,
    .touch_id = touch_id,
  };

  g_mutex_init (&inv.lock);
  g_cond_init (&inv.cond);
  g_idle_add (emit_touch_on_main, &inv);

  g_mutex_lock (&inv.lock);
  while (!inv.done)
    g_cond_wait (&inv.cond, &inv.lock);
  g_mutex_unlock (&inv.lock);

  g_cond_clear (&inv.cond);
  g_mutex_clear (&inv.lock);
  wl_display_roundtrip (display);
}


static void
edge_touch_down (void *data, struct wl_touch *wl_touch, uint32_t serial, uint32_t time,
                 struct wl_surface *surface, int32_t id, wl_fixed_t x, wl_fixed_t y)
{
  EdgeTouchClientState *state = data;

  state->got_down = TRUE;
  state->down_surface = surface;
}


static void
edge_touch_up (void *data, struct wl_touch *wl_touch, uint32_t serial, uint32_t time, int32_t id)
{
  EdgeTouchClientState *state = data;

  state->got_up = TRUE;
}


static void
edge_touch_motion (void *data, struct wl_touch *wl_touch, uint32_t time, int32_t id,
                   wl_fixed_t x, wl_fixed_t y)
{
  EdgeTouchClientState *state = data;

  state->got_motion = TRUE;
}


static void
edge_touch_frame (void *data, struct wl_touch *wl_touch)
{
}


static void
edge_touch_cancel (void *data, struct wl_touch *wl_touch)
{
  EdgeTouchClientState *state = data;

  state->got_cancel = TRUE;
}


static const struct wl_touch_listener edge_touch_listener = {
  .down = edge_touch_down,
  .up = edge_touch_up,
  .motion = edge_touch_motion,
  .frame = edge_touch_frame,
  .cancel = edge_touch_cancel,
};


static void
edge_drag_end (void *data, struct zphoc_draggable_layer_surface_v1 *drag_surface, uint32_t state)
{
  EdgeDragState *st = data;

  if (state == ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_FOLDED)
    st->got_folded = TRUE;
  else if (state == ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_UNFOLDED)
    st->got_unfolded = TRUE;
}


static void
edge_drag_dragged (void *data, struct zphoc_draggable_layer_surface_v1 *drag_surface, int32_t margin)
{
  EdgeDragState *st = data;

  st->got_dragged = TRUE;
  st->last_margin = margin;
}


static const struct zphoc_draggable_layer_surface_v1_listener edge_drag_listener = {
  .drag_end = edge_drag_end,
  .dragged = edge_drag_dragged,
};


static void
edge_seat_caps (void *data, struct wl_seat *seat, uint32_t caps)
{
}


static void
edge_seat_name (void *data, struct wl_seat *seat, const char *name)
{
}


static const struct wl_seat_listener edge_seat_listener = {
  .capabilities = edge_seat_caps,
  .name = edge_seat_name,
};


static void
edge_registry_global (void *data, struct wl_registry *registry, uint32_t name,
                      const char *interface, uint32_t version)
{
  EdgeTouchClientState *state = data;

  if (g_strcmp0 (interface, wl_seat_interface.name) == 0 && state->seat == NULL) {
    state->seat = wl_registry_bind (registry, name, &wl_seat_interface, 1);
    wl_seat_add_listener (state->seat, &edge_seat_listener, state);
  }
}


static void
edge_registry_remove (void *data, struct wl_registry *registry, uint32_t name)
{
}


static const struct wl_registry_listener edge_registry_listener = {
  .global = edge_registry_global,
  .global_remove = edge_registry_remove,
};


static void
reset_touch_state (EdgeTouchClientState *tc)
{
  tc->got_down = FALSE;
  tc->got_motion = FALSE;
  tc->got_up = FALSE;
  tc->got_cancel = FALSE;
  tc->down_surface = NULL;
}


static void
reset_drag_state (EdgeDragState *st)
{
  st->got_dragged = FALSE;
  st->got_folded = FALSE;
  st->got_unfolded = FALSE;
}


static gboolean
test_client_edge_swipe (PhocTestClientGlobals *globals, gpointer data)
{
  EdgeSwipeServerState *srv = data;
  EdgeTouchClientState tc = { 0 };
  EdgeDragState top_st = { 0 };
  EdgeDragState home_st = { 0 };
  struct wl_registry *registry;
  PhocTestLayerSurface *ls_top, *ls_home;
  struct zphoc_draggable_layer_surface_v1 *drag_top, *drag_home;

  registry = wl_display_get_registry (globals->display);
  wl_registry_add_listener (registry, &edge_registry_listener, &tc);
  wl_display_roundtrip (globals->display);
  g_assert_nonnull (tc.seat);

  tc.touch = wl_seat_get_touch (tc.seat);
  g_assert_nonnull (tc.touch);
  wl_touch_add_listener (tc.touch, &edge_touch_listener, &tc);

  /* Folded top-panel (32 px bar, drag_handle at HEIGHT - 32 like offset=0) */
  ls_top = phoc_test_layer_surface_new (globals, 0, EDGE_TOP_HEIGHT,
                                        PHOC_TEST_OPAQUE | PHOC_TEST_GREEN,
                                        ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
                                        ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
                                        ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT,
                                        EDGE_TOP_FOLDED);
  g_assert_nonnull (ls_top);
  zwlr_layer_surface_v1_set_layer (ls_top->layer_surface, ZWLR_LAYER_SHELL_V1_LAYER_TOP);
  wl_surface_commit (ls_top->wl_surface);
  wl_display_roundtrip (globals->display);
  drag_top = zphoc_layer_shell_effects_v1_get_draggable_layer_surface (
    globals->layer_shell_effects, ls_top->layer_surface);
  zphoc_draggable_layer_surface_v1_add_listener (drag_top, &edge_drag_listener, &top_st);
  zphoc_draggable_layer_surface_v1_set_margins (drag_top, -(EDGE_TOP_HEIGHT - EDGE_TOP_FOLDED), 0);
  zphoc_draggable_layer_surface_v1_set_threshold (drag_top, wl_fixed_from_double (0.3));
  zphoc_draggable_layer_surface_v1_set_drag_mode (
    drag_top, ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_MODE_HANDLE);
  zphoc_draggable_layer_surface_v1_set_drag_handle (drag_top, EDGE_TOP_HEIGHT - EDGE_TOP_FOLDED);
  zphoc_draggable_layer_surface_v1_set_exclusive (drag_top, EDGE_TOP_FOLDED);
  zphoc_draggable_layer_surface_v1_set_state (
    drag_top, ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_FOLDED);
  wl_surface_commit (ls_top->wl_surface);

  /* Unfolded home surface directly below top-panel (drag_handle=0 like 0-activity overview) */
  uint32_t home_h = globals->output_config.height - EDGE_TOP_FOLDED;

  ls_home = phoc_test_layer_surface_new (globals, 0, home_h,
                                         PHOC_TEST_OPAQUE | PHOC_TEST_BLUE,
                                         ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
                                         ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
                                         ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT,
                                         EDGE_BOTTOM_FOLDED);
  g_assert_nonnull (ls_home);
  zwlr_layer_surface_v1_set_layer (ls_home->layer_surface, ZWLR_LAYER_SHELL_V1_LAYER_TOP);
  wl_surface_commit (ls_home->wl_surface);
  wl_display_roundtrip (globals->display);
  drag_home = zphoc_layer_shell_effects_v1_get_draggable_layer_surface (
    globals->layer_shell_effects, ls_home->layer_surface);
  zphoc_draggable_layer_surface_v1_add_listener (drag_home, &edge_drag_listener, &home_st);
  zphoc_draggable_layer_surface_v1_set_margins (
    drag_home, -(int32_t)(home_h - EDGE_BOTTOM_FOLDED), 0);
  zphoc_draggable_layer_surface_v1_set_drag_mode (
    drag_home, ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_MODE_HANDLE);
  zphoc_draggable_layer_surface_v1_set_drag_handle (drag_home, 0);
  zphoc_draggable_layer_surface_v1_set_exclusive (drag_home, EDGE_BOTTOM_FOLDED);
  zphoc_draggable_layer_surface_v1_set_state (
    drag_home, ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_UNFOLDED);
  wl_surface_commit (ls_home->wl_surface);

  while (wl_display_dispatch (globals->display) != -1 &&
         (!top_st.got_folded || !home_st.got_unfolded)) {
  }

  /* 1. Tap at y=48 (below 32 px top bar) must reach ls_home without opening ls_top */
  reset_touch_state (&tc);
  reset_drag_state (&top_st);
  run_touch_gesture (srv, globals->display, 200, 48, 0, 0, 0, 1);
  g_assert_true (tc.got_down);
  g_assert_true (tc.down_surface == ls_home->wl_surface);
  g_assert_true (tc.got_up);
  g_assert_false (tc.got_cancel);
  g_assert_false (top_st.got_dragged);

  /* 2. Upward swipe from y=48 must stay on ls_home (not captured by folded ls_top) */
  reset_touch_state (&tc);
  reset_drag_state (&top_st);
  run_touch_gesture (srv, globals->display, 200, 48, 0, -24, 3, 2);
  g_assert_true (tc.got_down);
  g_assert_true (tc.down_surface == ls_home->wl_surface);
  g_assert_true (tc.got_up);
  g_assert_false (tc.got_cancel);
  g_assert_false (top_st.got_dragged);

  /* 3. Horizontal swipe from y=48 must stay on ls_home */
  reset_touch_state (&tc);
  reset_drag_state (&top_st);
  run_touch_gesture (srv, globals->display, 200, 48, 32, 0, 3, 3);
  g_assert_true (tc.got_down);
  g_assert_true (tc.down_surface == ls_home->wl_surface);
  g_assert_true (tc.got_up);
  g_assert_false (tc.got_cancel);
  g_assert_false (top_st.got_dragged);

  /* 4. Downward swipe starting at y=48 (inside 64 px edge zone) must cancel ls_home & unfold ls_top */
  reset_touch_state (&tc);
  reset_drag_state (&top_st);
  run_touch_gesture (srv, globals->display, 200, 48, 0, 220, 6, 4);
  while (wl_display_dispatch (globals->display) != -1 && !top_st.got_unfolded) {
  }
  g_assert_true (tc.got_down);
  g_assert_true (tc.down_surface == ls_home->wl_surface);
  g_assert_true (tc.got_cancel);
  g_assert_false (tc.got_up);
  g_assert_true (top_st.got_dragged);
  g_assert_true (top_st.got_unfolded);

  /* Re-fold ls_top and test exact y=0.0 start with drag_handle == HEIGHT - FOLDED */
  reset_drag_state (&top_st);
  zphoc_draggable_layer_surface_v1_set_state (
    drag_top, ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_FOLDED);
  wl_surface_commit (ls_top->wl_surface);
  while (wl_display_dispatch (globals->display) != -1 && !top_st.got_folded) {
  }

  reset_touch_state (&tc);
  reset_drag_state (&top_st);
  run_touch_gesture (srv, globals->display, 200, 0, 0, 220, 6, 5);
  while (wl_display_dispatch (globals->display) != -1 && !top_st.got_unfolded) {
  }
  g_assert_true (top_st.got_dragged);
  g_assert_true (top_st.got_unfolded);

  /* 5. With unfolded ls_home having an active drag handle (drag_handle=300, like 1+ activities),
   *    top-edge downward swipe from y=48 must still open ls_top rather than folding ls_home */
  reset_drag_state (&top_st);
  zphoc_draggable_layer_surface_v1_set_state (
    drag_top, ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_FOLDED);
  zphoc_draggable_layer_surface_v1_set_drag_handle (drag_home, 300);
  wl_surface_commit (ls_top->wl_surface);
  wl_surface_commit (ls_home->wl_surface);
  while (wl_display_dispatch (globals->display) != -1 && !top_st.got_folded) {
  }

  reset_touch_state (&tc);
  reset_drag_state (&top_st);
  reset_drag_state (&home_st);
  run_touch_gesture (srv, globals->display, 200, 48, 0, 220, 6, 6);
  while (wl_display_dispatch (globals->display) != -1 && !top_st.got_unfolded) {
  }
  g_assert_true (top_st.got_dragged);
  g_assert_true (top_st.got_unfolded);
  g_assert_false (home_st.got_dragged);

  /* 6. Fold both, then verify bottom-edge swipe UP from output_height - 30 unfolds ls_home */
  reset_drag_state (&top_st);
  reset_drag_state (&home_st);
  zphoc_draggable_layer_surface_v1_set_state (
    drag_top, ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_FOLDED);
  zphoc_draggable_layer_surface_v1_set_drag_handle (drag_home, 180);
  zphoc_draggable_layer_surface_v1_set_state (
    drag_home, ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_FOLDED);
  wl_surface_commit (ls_top->wl_surface);
  wl_surface_commit (ls_home->wl_surface);
  while (wl_display_dispatch (globals->display) != -1 &&
         (!top_st.got_folded || !home_st.got_folded)) {
  }

  reset_touch_state (&tc);
  reset_drag_state (&home_st);
  run_touch_gesture (srv, globals->display, 200,
                     globals->output_config.height - 30, 0, -220, 6, 7);
  while (wl_display_dispatch (globals->display) != -1 && !home_st.got_unfolded) {
  }
  g_assert_true (home_st.got_dragged);
  g_assert_true (home_st.got_unfolded);

  /* 7. Fold ls_home, map an XDG toplevel at y=32.., and verify y=48 swipe down opens ls_top
   *    and cancels touch on the XDG toplevel */
  PhocTestXdgToplevelSurface *xdg = phoc_test_xdg_toplevel_new_with_buffer (
    globals, 400, 400, "edge-xdg", PHOC_TEST_OPAQUE | PHOC_TEST_RED);
  g_assert_nonnull (xdg);

  reset_drag_state (&top_st);
  reset_drag_state (&home_st);
  zphoc_draggable_layer_surface_v1_set_state (
    drag_top, ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_FOLDED);
  zphoc_draggable_layer_surface_v1_set_state (
    drag_home, ZPHOC_DRAGGABLE_LAYER_SURFACE_V1_DRAG_END_STATE_FOLDED);
  wl_surface_commit (ls_top->wl_surface);
  wl_surface_commit (ls_home->wl_surface);
  while (wl_display_dispatch (globals->display) != -1 &&
         (!top_st.got_folded || !home_st.got_folded)) {
  }

  reset_touch_state (&tc);
  reset_drag_state (&top_st);
  run_touch_gesture (srv, globals->display, 200, 48, 0, 220, 6, 8);
  while (wl_display_dispatch (globals->display) != -1 && !top_st.got_unfolded) {
  }
  g_assert_true (tc.got_down);
  g_assert_true (tc.down_surface == xdg->wl_surface);
  g_assert_true (tc.got_cancel);
  g_assert_false (tc.got_up);
  g_assert_true (top_st.got_unfolded);

  phoc_test_xdg_toplevel_free (xdg);

  zphoc_draggable_layer_surface_v1_destroy (drag_home);
  zphoc_draggable_layer_surface_v1_destroy (drag_top);
  phoc_test_layer_surface_free (ls_home);
  phoc_test_layer_surface_free (ls_top);
  wl_touch_destroy (tc.touch);
  wl_seat_destroy (tc.seat);
  wl_registry_destroy (registry);
  wl_display_roundtrip (globals->display);

  return TRUE;
}


static void
test_layer_shell_effects_edge_swipe (void)
{
  EdgeSwipeServerState srv = { 0 };
  PhocTestClientIface iface = {
    .server_prepare = edge_swipe_server_prepare,
    .client_run = test_client_edge_swipe,
  };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, &srv);
}


int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  PHOC_TEST_ADD ("/phoc/layer-shell-effects/drag-surface/simple",
                 test_layer_shell_effects_drag_surface_simple);
  PHOC_TEST_ADD ("/phoc/layer-shell-effects/alpha-surface/simple",
                 test_layer_shell_effects_alpha_surface_simple);
  PHOC_TEST_ADD ("/phoc/layer-shell-effects/bind-surface/simple",
                 test_layer_shell_effects_stack_surface_simple);
  PHOC_TEST_ADD ("/phoc/layer-shell-effects/inert-surface",
                 test_layer_shell_effects_inert_surface);
  PHOC_TEST_ADD ("/phoc/layer-shell-effects/edge-swipe",
                 test_layer_shell_effects_edge_swipe);
  return g_test_run ();
}
