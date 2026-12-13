/*
 * Copyright (C) 2020 Purism SPC
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#include "testlib.h"

#include "xdg-shell-client-protocol.h"


typedef struct {
  gboolean auto_maximize;
  const char *screenshot_maximized;

} PhocTestXdgShellTestData;


static gboolean
test_client_xdg_shell_normal (PhocTestClientGlobals *globals, gpointer data)
{
  PhocTestXdgToplevelSurface *ls_green;

  ls_green = phoc_test_xdg_toplevel_new_with_buffer (globals,
                                                     0, 0,
                                                     NULL,
                                                     PHOC_TEST_OPAQUE | PHOC_TEST_GREEN);
  g_assert_nonnull (ls_green);
  phoc_assert_screenshot_timeout (globals, "test-xdg-shell-normal-1.png", 500);

  phoc_test_xdg_toplevel_free (ls_green);
  phoc_assert_screenshot_timeout (globals, "empty.png", 500);

  return TRUE;
}


static gboolean
test_client_xdg_shell_auto_maximized (PhocTestClientGlobals *globals, gpointer data)
{
  PhocTestXdgToplevelSurface *ls_green;

  ls_green = phoc_test_xdg_toplevel_new_with_buffer (globals,
                                                     0, 0,
                                                     NULL,
                                                     PHOC_TEST_OPAQUE | PHOC_TEST_GREEN);
  g_assert_nonnull (ls_green);
  phoc_assert_screenshot_timeout (globals, "test-xdg-shell-maximized-1.png", 500);

  phoc_test_xdg_toplevel_free (ls_green);
  phoc_assert_screenshot_timeout (globals, "empty.png", 500);

  return TRUE;
}


static gboolean
test_client_xdg_shell_toplevel_maximized (PhocTestClientGlobals *globals, gpointer data)
{
  PhocTestXdgToplevelSurface *xs;
  guint32 color = PHOC_TEST_OPAQUE | PHOC_TEST_GREEN;

  xs = phoc_test_xdg_toplevel_new_with_buffer (globals, 0, 0, "to-max", color);
  g_assert_nonnull (xs);

  /* Maximize */
  zwlr_foreign_toplevel_handle_v1_set_maximized (xs->foreign_toplevel->handle);
  wl_surface_commit (xs->wl_surface);
  wl_display_roundtrip (globals->display);
  /* We got the maximized size, update the buffer */
  phoc_test_xdg_update_buffer (globals, xs, color);
  phoc_assert_screenshot_timeout (globals, "test-xdg-shell-maximized-1.png", 500);

  /* Back to normal state */
  zwlr_foreign_toplevel_handle_v1_unset_maximized (xs->foreign_toplevel->handle);
  wl_display_roundtrip (globals->display);
  phoc_test_xdg_update_buffer (globals, xs, color);
  phoc_assert_screenshot_timeout (globals, "test-xdg-shell-normal-1.png", 500);

  phoc_test_xdg_toplevel_free (xs);
  phoc_assert_screenshot_timeout (globals, "empty.png", 500);

  return TRUE;
}


static gboolean
test_client_xdg_shell_toplevel_maximized_scale (PhocTestClientGlobals *globals, gpointer data)
{
  PhocTestXdgToplevelSurface *xs;
  guint32 color = PHOC_TEST_OPAQUE | PHOC_TEST_GREEN;

  xs = phoc_test_xdg_toplevel_new_with_buffer (globals, 0, 0, "to-max", color);
  g_assert_nonnull (xs);

  /* Maximize */
  zwlr_foreign_toplevel_handle_v1_set_maximized (xs->foreign_toplevel->handle);
  wl_surface_commit (xs->wl_surface);
  wl_display_roundtrip (globals->display);
  /* We got the maximized size, update the buffer */
  phoc_test_xdg_update_buffer (globals, xs, color);
  phoc_assert_screenshot_timeout (globals, "test-xdg-shell-maximized-2.5.png", 500);

  /* Back to normal state */
  zwlr_foreign_toplevel_handle_v1_unset_maximized (xs->foreign_toplevel->handle);
  wl_display_roundtrip (globals->display);
  phoc_test_xdg_update_buffer (globals, xs, color);
  phoc_assert_screenshot_timeout (globals, "test-xdg-shell-normal-2.5.png", 500);

  phoc_test_xdg_toplevel_free (xs);
  phoc_assert_screenshot_timeout (globals, "empty-2.5.png", 500);

  return TRUE;
}


static gboolean
test_client_xdg_shell_server_prepare (PhocServer *server, gpointer data)
{
  PhocDesktop *desktop = phoc_server_get_desktop (server);
  gboolean maximize = GPOINTER_TO_INT (data);
  g_autoptr (GSettings) settings = g_settings_new ("mobi.phosh.phoc");

  g_assert_nonnull (desktop);
  phoc_desktop_set_auto_maximize (desktop, maximize);
  g_settings_set_boolean (settings, "focus-frame", FALSE);

  return TRUE;
}


static void
test_xdg_shell_normal (void)
{
  PhocTestClientIface iface = {
    .server_prepare = test_client_xdg_shell_server_prepare,
    .client_run     = test_client_xdg_shell_normal,
    .debug_flags    = PHOC_SERVER_DEBUG_FLAG_DISABLE_ANIMATIONS,
  };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, GINT_TO_POINTER (FALSE));
}


static void
test_xdg_shell_auto_maximized (void)
{
  PhocTestClientIface iface = {
    .server_prepare = test_client_xdg_shell_server_prepare,
    .client_run     = test_client_xdg_shell_auto_maximized,
    .debug_flags    = PHOC_SERVER_DEBUG_FLAG_DISABLE_ANIMATIONS,
  };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, GINT_TO_POINTER (TRUE));
}


static void
test_xdg_shell_toplevel_maximized (void)
{
  PhocTestClientIface iface = {
    .server_prepare = test_client_xdg_shell_server_prepare,
    .client_run     = test_client_xdg_shell_toplevel_maximized,
    .debug_flags    = PHOC_SERVER_DEBUG_FLAG_DISABLE_ANIMATIONS,
  };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, GINT_TO_POINTER (FALSE));
}


static void
test_xdg_shell_toplevel_maximized_scale (void)
{
  PhocTestClientIface iface = {
    .server_prepare = test_client_xdg_shell_server_prepare,
    .client_run     = test_client_xdg_shell_toplevel_maximized_scale,
    .debug_flags    = PHOC_SERVER_DEBUG_FLAG_DISABLE_ANIMATIONS,
    .output_config  = (PhocTestOutputConfig){
      .width = 360,
      .height = 720,
      .scale = 2.5,
      .transform = WL_OUTPUT_TRANSFORM_270,
    },
  };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, GINT_TO_POINTER (FALSE));
}


static gboolean
test_client_xdg_shell_empty_app_id (PhocTestClientGlobals *globals, gpointer data)
{
  PhocTestXdgToplevelSurface *xs;

  xs = phoc_test_xdg_toplevel_new_with_buffer (globals,
                                               0, 0,
                                               "empty-app-id",
                                               PHOC_TEST_OPAQUE | PHOC_TEST_GREEN);
  g_assert_nonnull (xs);

  xdg_toplevel_set_app_id (xs->xdg_toplevel, "");
  wl_surface_commit (xs->wl_surface);
  wl_display_roundtrip (globals->display);

  xdg_toplevel_set_app_id (xs->xdg_toplevel, "org.example.App");
  wl_surface_commit (xs->wl_surface);
  wl_display_roundtrip (globals->display);

  xdg_toplevel_set_app_id (xs->xdg_toplevel, "");
  wl_surface_commit (xs->wl_surface);
  wl_display_roundtrip (globals->display);

  phoc_test_xdg_toplevel_free (xs);

  return TRUE;
}


static void
test_xdg_shell_toplevel_empty_app_id (void)
{
  PhocTestClientIface iface = {
    .server_prepare = test_client_xdg_shell_server_prepare,
    .client_run     = test_client_xdg_shell_empty_app_id,
    .debug_flags    = PHOC_SERVER_DEBUG_FLAG_DISABLE_ANIMATIONS,
  };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, GINT_TO_POINTER (FALSE));
}


int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  PHOC_TEST_ADD ("/phoc/xdg-shell/simple/normal", test_xdg_shell_normal);
  PHOC_TEST_ADD ("/phoc/xdg-shell/auto-maximize/normal", test_xdg_shell_auto_maximized);
  PHOC_TEST_ADD ("/phoc/xdg-shell/toplevel/maximize/normal", test_xdg_shell_toplevel_maximized);
  PHOC_TEST_ADD ("/phoc/xdg-shell/toplevel/maximize/scale",
                 test_xdg_shell_toplevel_maximized_scale);
  PHOC_TEST_ADD ("/phoc/xdg-shell/toplevel/empty-app-id",
                 test_xdg_shell_toplevel_empty_app_id);

  return g_test_run ();
}
