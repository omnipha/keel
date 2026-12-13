/*
 * Copyright (C) 2026 Phosh.mobi e.V.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "testlib.h"
#include "input.h"
#include "seat.h"

#include <wlr/backend.h>
#include <wlr/interfaces/wlr_keyboard.h>
#include <unistd.h>

static const struct wlr_keyboard_impl test_kbd_impl = {
  .name = "test-keyboard",
};

typedef struct {
  struct wlr_keyboard kbd1;
  struct wlr_keyboard kbd2;
  struct wl_listener  seat_destroy;
} SeatTestServerState;

typedef struct {
  struct wl_seat *seat;
  uint32_t        capabilities;
  gboolean        got_capabilities;
  gboolean        got_keymap;
  uint32_t        keymap_format;
  gboolean        got_enter;
  gboolean        got_modifiers;
  gboolean        keymap_before_enter;
  gboolean        keymap_before_modifiers;
} SeatTestClientState;


static void
on_server_seat_destroy (struct wl_listener *listener, void *data)
{
  SeatTestServerState *state = wl_container_of (listener, state, seat_destroy);

  wl_list_remove (&state->seat_destroy.link);
  wlr_keyboard_finish (&state->kbd1);
}


static gboolean
seat_keyboard_fallback_prepare (PhocServer *server, gpointer data)
{
  SeatTestServerState *state = data;
  PhocInput *input = phoc_server_get_input (server);
  PhocSeat *seat = phoc_input_get_seat (input, PHOC_CONFIG_DEFAULT_SEAT_NAME);

  g_assert_nonnull (seat);

  wlr_keyboard_init (&state->kbd1, &test_kbd_impl, "test-kbd-1");
  phoc_seat_add_device (seat, &state->kbd1.base);
  g_assert_true (wlr_seat_get_keyboard (seat->seat) == &state->kbd1);

  wlr_keyboard_init (&state->kbd2, &test_kbd_impl, "test-kbd-2");
  phoc_seat_add_device (seat, &state->kbd2.base);
  g_assert_true (wlr_seat_get_keyboard (seat->seat) == &state->kbd2);

  /* Destroying the active keyboard must fall back to the remaining keyboard
     instead of leaving WL_SEAT_CAPABILITY_KEYBOARD with a NULL seat keyboard. */
  wlr_keyboard_finish (&state->kbd2);
  g_assert_true (phoc_seat_has_keyboard (seat));
  g_assert_true (wlr_seat_get_keyboard (seat->seat) == &state->kbd1);

  state->seat_destroy.notify = on_server_seat_destroy;
  wl_signal_add (&phoc_server_get_backend (server)->events.destroy,
                 &state->seat_destroy);

  return TRUE;
}


static void
handle_seat_capabilities (void *data, struct wl_seat *wl_seat, uint32_t caps)
{
  SeatTestClientState *state = data;

  state->capabilities = caps;
  state->got_capabilities = TRUE;
}


static void
handle_seat_name (void *data, struct wl_seat *wl_seat, const char *name)
{
}


static const struct wl_seat_listener seat_listener = {
  .capabilities = handle_seat_capabilities,
  .name = handle_seat_name,
};


static void
handle_keyboard_keymap (void *data, struct wl_keyboard *wl_keyboard,
                        uint32_t format, int32_t fd, uint32_t size)
{
  SeatTestClientState *state = data;

  state->got_keymap = TRUE;
  state->keymap_format = format;
  close (fd);
}


static void
handle_keyboard_enter (void *data, struct wl_keyboard *wl_keyboard, uint32_t serial,
                       struct wl_surface *surface, struct wl_array *keys)
{
  SeatTestClientState *state = data;

  state->got_enter = TRUE;
  state->keymap_before_enter = state->got_keymap;
}


static void
handle_keyboard_leave (void *data, struct wl_keyboard *wl_keyboard, uint32_t serial,
                       struct wl_surface *surface)
{
}


static void
handle_keyboard_key (void *data, struct wl_keyboard *wl_keyboard, uint32_t serial,
                     uint32_t time, uint32_t key, uint32_t key_state)
{
}


static void
handle_keyboard_modifiers (void *data, struct wl_keyboard *wl_keyboard, uint32_t serial,
                           uint32_t mods_depressed, uint32_t mods_latched,
                           uint32_t mods_locked, uint32_t group)
{
  SeatTestClientState *state = data;

  state->got_modifiers = TRUE;
  state->keymap_before_modifiers = state->got_keymap;
}


static void
handle_keyboard_repeat_info (void *data, struct wl_keyboard *wl_keyboard,
                             int32_t rate, int32_t delay)
{
}


static const struct wl_keyboard_listener keyboard_listener = {
  .keymap = handle_keyboard_keymap,
  .enter = handle_keyboard_enter,
  .leave = handle_keyboard_leave,
  .key = handle_keyboard_key,
  .modifiers = handle_keyboard_modifiers,
  .repeat_info = handle_keyboard_repeat_info,
};


static void
handle_registry_global (void *data, struct wl_registry *registry, uint32_t name,
                        const char *interface, uint32_t version)
{
  SeatTestClientState *state = data;

  if (g_strcmp0 (interface, wl_seat_interface.name) == 0 && state->seat == NULL) {
    state->seat = wl_registry_bind (registry, name, &wl_seat_interface, 1);
    wl_seat_add_listener (state->seat, &seat_listener, state);
  }
}


static void
handle_registry_global_remove (void *data, struct wl_registry *registry, uint32_t name)
{
}


static const struct wl_registry_listener registry_listener = {
  .global = handle_registry_global,
  .global_remove = handle_registry_global_remove,
};


static gboolean
seat_keyboard_fallback_client (PhocTestClientGlobals *globals, gpointer data)
{
  SeatTestClientState client_state = { 0 };
  struct wl_registry *registry;
  struct wl_keyboard *kbd;
  PhocTestXdgToplevelSurface *surface;

  registry = wl_display_get_registry (globals->display);
  wl_registry_add_listener (registry, &registry_listener, &client_state);
  wl_display_roundtrip (globals->display);
  wl_display_roundtrip (globals->display);

  g_assert_nonnull (client_state.seat);
  g_assert_true (client_state.got_capabilities);
  g_assert_true ((client_state.capabilities & WL_SEAT_CAPABILITY_KEYBOARD) != 0);

  kbd = wl_seat_get_keyboard (client_state.seat);
  g_assert_nonnull (kbd);
  wl_keyboard_add_listener (kbd, &keyboard_listener, &client_state);
  wl_display_roundtrip (globals->display);

  g_assert_true (client_state.got_keymap);
  g_assert_cmpuint (client_state.keymap_format, ==, WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1);

  surface = phoc_test_xdg_toplevel_new_with_buffer (globals, 0, 0, "seat-test",
                                                    PHOC_TEST_OPAQUE | PHOC_TEST_GREEN);
  g_assert_nonnull (surface);
  wl_display_roundtrip (globals->display);

  g_assert_true (client_state.got_enter);
  g_assert_true (client_state.got_modifiers);
  g_assert_true (client_state.keymap_before_enter);
  g_assert_true (client_state.keymap_before_modifiers);

  phoc_test_xdg_toplevel_free (surface);
  wl_keyboard_destroy (kbd);
  wl_seat_destroy (client_state.seat);
  wl_registry_destroy (registry);
  wl_display_roundtrip (globals->display);

  return TRUE;
}


static void
test_seat_keyboard_fallback (void)
{
  SeatTestServerState server_state = { 0 };
  PhocTestClientIface iface = {
    .server_prepare = seat_keyboard_fallback_prepare,
    .client_run = seat_keyboard_fallback_client,
  };

  phoc_test_client_run (TEST_PHOC_CLIENT_TIMEOUT, &iface, &server_state);
}


int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  PHOC_TEST_ADD ("/phoc/seat/keyboard-fallback", test_seat_keyboard_fallback);

  return g_test_run ();
}
