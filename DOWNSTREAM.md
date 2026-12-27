# Origin and credits

keel is an independent fork of **phoc** (Wayland compositor).

- Upstream: https://gitlab.gnome.org/World/Phosh/phoc
- Imported version: v0.59.0
- Upstream commit: caebbe49fc18ae34af73e8517ced4313000ab65c
- Import: single commit without upstream history. The full history is at upstream up to the commit above.
- License: GPL-3.0-or-later for the project as a whole. Some files use other licenses: `LICENSES/` (GPL-3.0-or-later, LGPL-2.1-or-later, MIT), `.reuse/dep5` (per-file licenses), `debian/copyright`. Copyright notices in source files are unchanged.
- Credits: the Phosh authors and contributors (Purism SPC, the GNOME community and others).

The name Phosh belongs to the upstream project. This project is not affiliated with or endorsed by upstream.

## Deviations from upstream

- README, `DOWNSTREAM.md`, `AGENTS.md` are Omnipha-specific.
- `examples/wlls.c`: guard `PIDFD_GET_INFO` usage with `defined(PIDFD_GET_INFO)` so builds succeed against Linux < 6.13 headers (e.g. Debian trixie `linux-libc-dev` 6.12).
- `subprojects/packagefiles/wlroots/0002-Allow-building-against-Debian-13-dependencies.patch` (via `subprojects/wlroots.wrap`): relaxes embedded wlroots 0.20.2 version checks for Debian 13 (`libdrm >= 2.4.124`, `xkbcommon >= 1.7.0`, `pixman-1 >= 0.43.0`), guards post-2.4.124 `DRM_FORMAT_*` entries and `PIXMAN_a16b16g16r16` (`>= 0.46.0`) behind preprocessor checks, and provides `"Compose"`/`"Kana"` fallback strings for `xkbcommon` 1.7.0.
- `subprojects/packagefiles/wlroots/0003-output-management-Track-custom-modes-per-client.patch` (via `subprojects/wlroots.wrap`): track `wlr_output_management_v1` virtual/custom mode resources per client (`head_client_has_custom_mode_resource()`) so re-enabling a custom-mode output after another client already bound it no longer trips `assert(found)` in `head_send_state()` (`omnipha/keel#16`, refs `omnipha/linux-samsung-s21-exynos2100#70`).
- `subprojects/packagefiles/wlroots/0004-backend-libinput-add-support-for-v1.33.patch` (via `subprojects/wlroots.wrap`, ported from upstream `wlroots` commit `34faf7a8f48513729856b505324b9dcefc5247c9`, MIT): add `HAVE_LIBINPUT_SWITCH_CAMERA_LENS_COVER` / `WLR_SWITCH_TYPE_CAMERA_LENS_COVER` so embedded `wlroots` compiles cleanly against `libinput >= 1.33.0` under `-Werror=switch`.
- Host chroot build recipe installs `wayland` 1.24.0 (`--prefix=/opt/omnipha`) and `wayland-protocols` 1.50 (`--prefix=/opt/omnipha`) ahead of pkg-config search paths for embedded wlroots 0.20.2.
- Coordinated rename (`omnipha/keel#1`):
  - Renamed Meson project (`keel`), compositor binary (`keel`), helper binary (`keel-outputs-states`), library (`libkeel`), `pkgdatadir` (`/share/keel`), dev scripts (`keel-dev`), config default (`keel.ini` with compatibility fallback to `phoc.ini`), manpages/docs, `.gitlab-ci.yml`, and Debian packaging (`Source: keel`, `Package: keel` with `Provides`/`Replaces`/`Conflicts: phoc`).
  - Kept unchanged for external ABI/API compatibility with Wayland/D-Bus clients, GSettings consumers, and internal code: D-Bus interface/name `mobi.phosh.Phoc.DebugControl`, desktop ID `mobi.phosh.Phoc.desktop` (with `Exec=@bindir@/keel`), GSettings schema IDs (`mobi.phosh.phoc`, `sm.puri.phoc`), Wayland protocol XMLs (`phoc-*`, `phosh-private`), debug env `PHOC_DEBUG`, C symbols (`Phoc*`/`phoc_*`), copyright/license headers, upstream URLs/credits, and upstream commit SHA.
- `src/output-cutouts.c`: log missing `libgmobile` display panel entries via `g_debug` instead of `g_warning` (`omnipha/keel#6`).
- `src/output.c`: treat `Unknown-` DRM outputs (such as `simpledrm`'s `Unknown-1`) as built-in panels in `phoc_output_is_builtin()` so touchscreen input maps to the internal display across rotations (`omnipha/keel#13`).
- `src/layer-surface.c`: clear any unacked `pending_serial` and notify `PhocLayoutTransaction` on `handle_unmap()` and `phoc_layer_surface_finalize()` so unmapped/closed layer surfaces do not leave pending configures timing out after 3000 ms (`omnipha/keel#16`, refs `omnipha/linux-samsung-s21-exynos2100#70`).
- `src/layer-shell.c`, `src/layer-surface.c`, `src/output.c`: gracefully close layer surfaces on zero/inert/disabled unpositioned outputs without `g_critical`, arrange layers on output re-enable and on initial commit after unmap when geometry is unchanged (`!configured`), skip disabled outputs in `phoc_layer_shell_arrange()`, and honor non-preferred fixed modes in `phoc_output_config_head_to_output_config()` (`omnipha/keel#16`, refs `omnipha/linux-samsung-s21-exynos2100#70`).
- `src/layer-shell-effects.c`: guard inert `wlr_layer_surface == NULL` in `handle_get_{draggable,alpha,stacked}_layer_surface()` and `handle_stacked_layer_surface_stack_{above,below}()` so closed layer surfaces return inert effect objects instead of dereferencing `NULL` or raising a protocol error (`omnipha/keel#16`, refs `omnipha/linux-samsung-s21-exynos2100#70`).
- `src/xwayland-surface.c`, `src/xwayland-unmanaged.c`: map already-committed `wlr_surface` buffers in `handle_associate()` when Xwayland commits its Wayland buffer before X11 `WL_SURFACE_ID`/`WL_SURFACE_SERIAL` association completes.
- `tests/testlib.c`, `tests/testlib.h`, `tests/test-xwayland.c`, `tests/test-xdg-shell.c`: add `phoc_test_wait_for_screenshot()` / `phoc_assert_screenshot_timeout()` so Xwayland frame presentation does not race a fixed `20 ms` sleep after `XCB_MAP_NOTIFY`/`XCB_UNMAP_NOTIFY`, and call `wl_display_roundtrip()` after `set_maximized`/`unset_maximized` before updating XDG toplevel buffers.
- `src/phosh-private.c`, `tests/test-phosh-private.c`: guard `view->wlr_surface` in `handle_get_thumbnail()` and `thumbnail_frame_handle_copy()` so unmapped/closing views send `zwlr_screencopy_frame_v1.failed` instead of dereferencing `NULL`, with regression coverage in `/phoc/phosh/thumbnail/get-view-gone`.
- `protocols/phosh-private.xml`, `src/phosh-private.c`, `src/view.{c,h}`, `src/desktop.c`, `src/output.c`: bump `phosh_private` to version `9` and add `move_to_output(toplevel, output)` backed by `phoc_view_move_to_output()` (also reused by `phoc_view_move_to_next_output()` using view center coordinates); unfullscreen views on disabled outputs in `output_manager_apply_config()`, and re-arrange views whose center falls outside all active layout outputs onto the built-in (or center) fallback output in `handle_layout_change()` so windows return to `DSI-1` at its usable size on external-monitor unplug or disable (`omnipha/linux-qualcomm-sm8350#178`).
- `src/layer-shell-effects.{c,h}`, `src/desktop.{c,h}`, `src/cursor.c`, `tests/test-layer-shell-effects.c`: add top-edge swipe fallback (`PHOC_DRAG_TOP_EDGE_SWIPE_HEIGHT`, 64 px) for folded `DRAG_FROM_TOP` surfaces over unfolded home/apps (`omnipha/deck#83`), sync `point_is_handle()` with live `layer_surface->geo` (`>=` at `y=0`), reject wrong-direction drags on folded surfaces and skip no-op slides on unaccepted `drag_end()`, and keep `on_swipe()` scoped to `swipe_drag_surface`, with regression coverage in `/phoc/layer-shell-effects/edge-swipe`.

- Debian trixie packaging (`debian/control`, `debian/rules`):
  - Relax `libxkbcommon-dev` from `>= 1.8.0` to `>= 1.7.0` so `dpkg-shlibdeps` does not emit an unsatisfiable `libxkbcommon0 (>= 1.8.0)` dependency on Debian 13 (1.7.0-2).
  - `Provides: phoc (= ${binary:Version})` so versioned dependencies (e.g. `phosh-mobile-settings`) are satisfied cleanly under `/usr`.
  - Under `pkg.keel.embedwlroots`, pass `--force-fallback-for=gmobile,gvdb` with `--default-library=static` so `gmobile` (>= 0.6.0) builds statically without system `libgmobile0`.
  - Support `nodoc` profile (`-Dman=false` and skipping `dh_installman`).
  - Support `pkg.keel.privatewayland` profile to bundle `libwayland-server.so.0` (1.24.0) under `/usr/lib/<multiarch>/keel/` via `DT_RPATH` without colliding with Debian 13's `libwayland-server0` (1.23.1).

## Following upstream

Upstream is not merged automatically. Look at upstream releases and security fixes, and port what is needed by hand. Note the upstream version or commit in the commit message.
