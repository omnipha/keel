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

## Following upstream

Upstream is not merged automatically. Look at upstream releases and security fixes, and port what is needed by hand. Note the upstream version or commit in the commit message.
