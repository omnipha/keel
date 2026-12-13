# keel

The Omnipha phone compositor, based on wlroots. Runs deck and its apps on Omnipha phones.

Part of [Omnipha](https://github.com/omnipha): kernels and userspace for current phones, running Debian. keel is an independent fork of [phoc](https://gitlab.gnome.org/World/Phosh/phoc) (v0.59.0) and is developed here from now on. It is not affiliated with or endorsed by the upstream project.

keel is part of a three-repo set: [deck](https://github.com/omnipha/deck) (shell), keel (compositor), [rudder](https://github.com/omnipha/rudder) (on-screen keyboard). The shared mobile Chromium setup for this stack lives in [deck (`contrib/console-ui/`)](https://github.com/omnipha/deck/tree/main/contrib/console-ui).

## Status

- Forked from upstream phoc v0.59.0; project, binary (`keel`), tool (`keel-outputs-states`), library (`libkeel`), config (`keel.ini` with `phoc.ini` compatibility fallback), docs, and Debian packaging (`keel`) are renamed from `phoc` (`omnipha/keel#1`).
- Origin, credits and deviations (including preserved external ABI identifiers): [DOWNSTREAM.md](DOWNSTREAM.md).

## Build

```sh
sudo apt -y install build-essential
sudo apt -y build-dep .
meson setup _build
meson compile -C _build
xvfb-run meson test -C _build
```

This expects system wlroots 0.20 (>= 0.20.2). To build wlroots from source instead:

```sh
meson setup -Dembed-wlroots=enabled --default-library=static _build
```

## Run

```sh
./_build/run
```

Configuration is via GSettings (`mobi.phosh.phoc`) and `keel.ini` (fallback `phoc.ini`; see `src/keel.ini.example`). Debug with `G_MESSAGES_DEBUG=all` and `PHOC_DEBUG=help keel`.

## Layout

- `src/` compositor code, `protocols/` Wayland protocol XML, `data/` schemas, `debian/` packaging.
- Requires meson >= 0.63.0.

## License

Mainly GPL-3.0-or-later. Individual files carry other licenses; see `LICENSES/` (GPL-3.0-or-later, LGPL-2.1-or-later, MIT), `.reuse/dep5` (per-file licenses), `debian/copyright`. Copyright notices in source files are unchanged.

## Credits

Based on the work of the Phosh authors and contributors (Purism SPC, the GNOME community and others).

## Contributing

See [AGENTS.md](AGENTS.md) and the [org conventions](https://github.com/omnipha/.github). English only, one fix per PR, sign commits (`git commit -s`).
