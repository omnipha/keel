# AGENTS.md

Org-wide rules: https://github.com/omnipha/.github/blob/main/AGENTS.md. English only, facts and commands, one fix per PR, `git commit -s`, never force-push shared branches.

## What this is
keel: Omnipha fork of phoc v0.59.0 (Wayland compositor). Binary: `keel` (`keel-outputs-states` helper). Build system: meson.

## Build and test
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

## Conventions
- Record every deviation from upstream in `DOWNSTREAM.md`.
- Keep copyright notices and license headers of existing files.
- New files: SPDX header, same license as the project (GPL-3.0-or-later).
- Coordinated rename (deck, keel, rudder) tracks `omnipha/keel#1`; external ABI IDs kept per `DOWNSTREAM.md`.
- No history from upstream is kept; do not force-push `main`.
