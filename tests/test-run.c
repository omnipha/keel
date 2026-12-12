/*
 * Copyright (C) 2020 Purism SPC
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#include "testlib.h"
#include "server.h"

#include <signal.h>
#include <unistd.h>
#include <wayland-client-core.h>

static gboolean
on_timer_expired (gpointer unused)
{
  /* Compositor did not quit in time */
  g_assert_not_reached ();
  return FALSE;
}

static void
test_phoc_run_session_success (void)
{
  PhocConfig *config = phoc_config_new_from_file (TEST_PHOC_INI);
  g_autoptr (PhocServer) server = phoc_server_get_default ();
  g_autoptr (GMainLoop) loop = g_main_loop_new (NULL, FALSE);

  g_assert_true (PHOC_IS_SERVER (server));
  g_assert_true (config);

  g_assert_true (phoc_server_setup (server, config, "/bin/true", loop,
                                    PHOC_SERVER_FLAG_NONE));
  g_timeout_add_seconds (TEST_PHOC_CLIENT_TIMEOUT, on_timer_expired, NULL);
  g_main_loop_run (loop);
  g_assert_cmpint (phoc_server_get_session_exit_status (server), ==, 0);
}

static void
test_phoc_run_session_failure (void)
{
  PhocConfig *config = phoc_config_new_from_file (TEST_PHOC_INI);
  g_autoptr (PhocServer) server = phoc_server_get_default ();
  g_autoptr (GMainLoop) loop = g_main_loop_new (NULL, FALSE);

  g_assert_true (PHOC_IS_SERVER (server));
  g_assert_true (config);

  g_assert_true (phoc_server_setup (server, config, "/bin/false", loop,
                                    PHOC_SERVER_FLAG_NONE));
  g_timeout_add_seconds (TEST_PHOC_CLIENT_TIMEOUT, on_timer_expired, NULL);
  g_main_loop_run (loop);
  g_assert_cmpint (phoc_server_get_session_exit_status (server), ==, 1);
}

static gboolean
on_disconnect_client (gpointer data)
{
  struct wl_display **client_display = data;

  if (*client_display) {
    wl_display_disconnect (*client_display);
    *client_display = NULL;
  }
  return G_SOURCE_REMOVE;
}


static gboolean
on_send_signal (gpointer data)
{
  int signum = GPOINTER_TO_INT (data);

  raise (signum);
  return G_SOURCE_REMOVE;
}


static void
run_client_drain_test (const char *exec,
                       gboolean    send_sighup_sigterm,
                       guint       disconnect_delay_ms,
                       gint64      min_elapsed_us)
{
  PhocConfig *config = phoc_config_new_from_file (TEST_PHOC_INI);
  g_autoptr (PhocServer) server = phoc_server_get_default ();
  g_autoptr (GMainLoop) loop = g_main_loop_new (NULL, FALSE);
  struct wl_display *client_display;
  guint timeout_id;
  gint64 start_us, elapsed_us;

  g_assert_true (PHOC_IS_SERVER (server));
  g_assert_true (config);

  g_assert_true (phoc_server_setup (server, config, exec, loop, PHOC_SERVER_FLAG_NONE));
  client_display = wl_display_connect (NULL);
  g_assert_nonnull (client_display);

  timeout_id = g_timeout_add_seconds (TEST_PHOC_CLIENT_TIMEOUT, on_timer_expired, NULL);
  if (send_sighup_sigterm) {
    g_timeout_add (40, on_send_signal, GINT_TO_POINTER (SIGHUP));
    g_timeout_add (55, on_send_signal, GINT_TO_POINTER (SIGTERM));
  }
  g_timeout_add (disconnect_delay_ms, on_disconnect_client, &client_display);

  start_us = g_get_monotonic_time ();
  g_main_loop_run (loop);
  elapsed_us = g_get_monotonic_time () - start_us;

  g_source_remove (timeout_id);
  g_assert_null (client_display);
  g_assert_cmpint (phoc_server_get_session_exit_status (server), ==, 0);
  g_assert_cmpint (elapsed_us, >=, min_elapsed_us);
}


static void
test_phoc_run_session_drains_clients (void)
{
  run_client_drain_test ("/bin/true", FALSE, 150, 120 * 1000);
}


static void
test_phoc_run_sighup_then_sigterm_drains_clients (void)
{
  run_client_drain_test ("sh -c 'trap \"exit 0\" TERM; sleep 5 & wait'", TRUE, 220, 190 * 1000);
}


int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  PHOC_TEST_ADD ("/phoc/run/session_success", test_phoc_run_session_success);
  PHOC_TEST_ADD ("/phoc/run/session_failure", test_phoc_run_session_failure);
  PHOC_TEST_ADD ("/phoc/run/session_drains_clients", test_phoc_run_session_drains_clients);
  PHOC_TEST_ADD ("/phoc/run/sighup_then_sigterm_drains_clients",
                 test_phoc_run_sighup_then_sigterm_drains_clients);

  return g_test_run ();
}
