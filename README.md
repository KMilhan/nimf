# Nimfx

[![Build](https://github.com/KMilhan/nimfx/actions/workflows/build.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimfx/actions/workflows/build.yml)
[![Memory safety](https://github.com/KMilhan/nimfx/actions/workflows/memory.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimfx/actions/workflows/memory.yml)
[![Distribution regression](https://github.com/KMilhan/nimfx/actions/workflows/regression.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimfx/actions/workflows/regression.yml)
![version](https://img.shields.io/badge/version-1.4.19-blue)

**English** | [한국어](README-ko.md)

Nimfx is an input method framework for typing Korean, Japanese and Chinese on Linux.

This project is based on the work of the [HamoniKR Team](https://hamonikr.org), who continued the original Nimf by Hodong Kim. It started from [hamonikr/nimf](https://github.com/hamonikr/nimf) 1.4.19. It now has its own name and is developed separately. HamoniKR releases do not contain the changes listed below.

## Changes since HamoniKR 1.4.19

- The settings window, candidate window and preedit window use GTK4.
- The Wayland service supports `zwp_input_method_v2` and falls back to `zwp_input_method_v1`.
- An IBus engine reaches apps that accept input only through GNOME, such as JetBrains IDEs in Wayland mode.
- Mozc replaces Anthy as the Japanese engine.
- The tray icon uses StatusNotifierItem over D-Bus and no longer needs `libayatana-appindicator`.
- Password fields use the system keyboard, and your language comes back when you leave them. This also works when `sudo`, `su` or `ssh` asks for a password in GNOME Terminal, Ptyxis and other VTE terminals. [INSTALL.md](INSTALL.md#password-fields) lists the cases that do not work.
- The GTK2 input module is gone.

## What it supports

| Language | Engine | Notes |
|---|---|---|
| Korean | `libhangul` | Dubeolsik, Sebeolsik and custom layouts |
| Japanese | Mozc | `Ctrl+Alt+J` switches to it. Needs `mozc_emacs_helper`. The deb and rpm packages install it. On Arch, install `emacs-mozc` from the AUR. |
| Chinese | `librime` | Traditional and simplified |

Nimfx works on X11 and Wayland. It has input modules for GTK3, GTK4, Qt5 and Qt6, an IBus engine, and an XIM server for other X11 programs.

The old m17n engine is not built by default and is not tested.

## Installation

There is no release to download yet, so you build the package yourself. For example, on Ubuntu 24.04:

```bash
sudo apt install git podman
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh ubuntu.2404
sudo apt install ./dist/ubuntu.2404/nimfx_*.deb
im-config -n nimfx
```

Then log out and log in again. The `Hangul` key switches between English and Korean. `nimfx-settings` changes the keys, the languages and the keyboard layout.

[INSTALL.md](INSTALL.md) has the steps for every distribution and desktop:

- Packages for [Ubuntu and Debian](INSTALL.md#ubuntu-and-debian), [Fedora](INSTALL.md#fedora), [openSUSE](INSTALL.md#opensuse-leap-161), [Arch Linux](INSTALL.md#arch-linux) and [other distributions](INSTALL.md#other-distributions)
- Setup for [GNOME](INSTALL.md#gnome-on-wayland), [KDE](INSTALL.md#kde-plasma-on-wayland), [Cinnamon](INSTALL.md#cinnamon-on-wayland) and [sway, labwc, Hyprland and Wayfire](INSTALL.md#sway-labwc-hyprland-and-wayfire)
- Moving from [Fcitx5](INSTALL.md#moving-from-fcitx5), [IBus](INSTALL.md#moving-from-ibus) or [Nimf](INSTALL.md#moving-from-nimf)

The `install` script downloads a release, so it will not work until the first release is out. The packages on the HamoniKR release page contain HamoniKR's Nimf, without the changes above.

## Documentation

- [INSTALL.md](INSTALL.md): installation, setup and moving from another input method
- [BUILD.md](BUILD.md): dependencies, configure options and debugging
- [DOCKER-BUILD.md](DOCKER-BUILD.md): package builds with Podman (Korean)
- [BENCHMARK.md](BENCHMARK.md): input latency compared with HamoniKR Nimf and other frameworks
- [docs/memory-safety.md](docs/memory-safety.md): ownership rules and sanitizer checks
- [tests/regression](tests/regression/README.md): package tests in sway and KWin

## Contributing

Open a pull request against `master` in this repository. If a problem also occurs in HamoniKR's release, report it to [hamonikr/nimf](https://github.com/hamonikr/nimf/issues) as well.

## Credits and license

Based on the work of the [HamoniKR Team](https://hamonikr.org) and the original [Nimf](https://gitlab.com/nimf-i18n/nimf) by Hodong Kim. You can support the HamoniKR Team on [Liberapay](https://liberapay.com/hamonikr/).

Nimfx is licensed under the GNU Lesser General Public License, version 3 or later. See [COPYING](COPYING).
