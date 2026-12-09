/*
 * Copyright (C) 2022 Purism SPC
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#include "testlib-layer-shell.h"
#include "desktop.h"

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
  return g_test_run ();
}
