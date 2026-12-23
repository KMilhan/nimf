# Nimf

[![Build](https://github.com/KMilhan/nimf/actions/workflows/build.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimf/actions/workflows/build.yml)
[![Memory safety](https://github.com/KMilhan/nimf/actions/workflows/memory.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimf/actions/workflows/memory.yml)
[![Distribution regression](https://github.com/KMilhan/nimf/actions/workflows/regression.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimf/actions/workflows/regression.yml)
![version](https://img.shields.io/badge/version-1.4.19-blue)

**English** | [한국어](README-ko.md)

Nimf is an input method framework for typing Korean, Japanese and Chinese on Linux.

This repository is based on the work of the [HamoniKR Team](https://hamonikr.org), who continued the original Nimf by Hodong Kim. It starts from [hamonikr/nimf](https://github.com/hamonikr/nimf) 1.4.19 and is developed separately. HamoniKR releases do not contain the changes listed below.

![Nimf settings](docs/nimf.png)

## Changes since HamoniKR 1.4.19

- The settings window, candidate window and preedit window use GTK4.
- The Wayland service supports `zwp_input_method_v2` and falls back to `zwp_input_method_v1`.
- An IBus engine reaches apps that accept input only through GNOME, such as JetBrains IDEs in Wayland mode.
- Mozc is available as a second Japanese engine.
- The tray icon uses StatusNotifierItem over D-Bus and no longer needs `libayatana-appindicator`.
- The GTK2 and Qt5 input modules are gone.

## What it supports

| Language | Engine | Notes |
|---|---|---|
| Korean | `libhangul` | Dubeolsik, Sebeolsik and custom layouts |
| Japanese | `anthy-unicode` or `anthy` | |
| Japanese | Mozc | Off by default. Install `mozc_emacs_helper` (`emacs-mozc-bin` on Debian and Ubuntu), then turn Mozc on in `nimf-settings`. |
| Chinese | `librime` | Traditional and simplified |

Nimf works on X11 and Wayland. It has input modules for GTK3, GTK4 and Qt6, an IBus engine, and an XIM server for other X11 programs.

The old m17n engine is not built by default and is not tested.

## Installation

This repository has no binary releases yet, so you build Nimf yourself. The `install` script and the packages on the HamoniKR release page install HamoniKR's version, without the changes above.

### Build a package

The build script needs Podman. It builds in a container and writes the package to `dist/<target>/`.

```bash
git clone --recurse-submodules https://github.com/KMilhan/nimf
cd nimf
./scripts/build-docker.sh ubuntu.2404
```

| Distribution | x86_64 target | arm64 target |
|---|---|---|
| Ubuntu 22.04 | `ubuntu.2204` | |
| Ubuntu 24.04 | `ubuntu.2404` | `ubuntu.2404.arm64` |
| Ubuntu 26.04 | `ubuntu.2604` | `ubuntu.2604.arm64` |
| Debian 12 | `debian.bookworm` | `debian.bookworm.arm64` |
| Debian 13 | `debian.trixie` | `debian.trixie.arm64` |
| Fedora (latest) | `fedora.latest` | `fedora.latest.arm64` |
| openSUSE Leap 16.1 | `opensuse` | `opensuse.arm64` |

The [regression tests](tests/regression/README.md) cover x86_64 only. To build an arm64 target on an x86_64 machine, run `./scripts/setup-multiarch.sh` once first.

Install the package that matches your distribution:

```bash
# Ubuntu, Debian
sudo apt install ./dist/ubuntu.2404/nimf_*.deb

# Fedora
sudo dnf install ./dist/fedora.latest/nimf-[0-9]*.x86_64.rpm

# openSUSE
sudo zypper install ./dist/opensuse/nimf-[0-9]*.x86_64.rpm
```

On Arch Linux, build from source as described below. The `arch` target and `PKGBUILD` download HamoniKR's release instead of this repository.

### Build from source

Install the dependencies for your distribution from [BUILD.md](BUILD.md), then run:

```bash
git clone --recurse-submodules https://github.com/KMilhan/nimf
cd nimf
NOCONFIGURE=1 ./autogen.sh
./configure --prefix=/usr/local
make -j "$(nproc)"
sudo make install
```

`./configure --help` lists the options, such as `--disable-x11` for a Wayland-only build.

## Setup

On Debian and Ubuntu, run `im-config -n nimf`. The package starts Nimf when you log in.

On other distributions, or after a build from source, start Nimf at login yourself. From the repository directory:

```bash
mkdir -p ~/.config/autostart
cp debian/nimf-autostart.desktop ~/.config/autostart/
```

Then set these variables in `~/.xprofile`. For a Wayland session, put them in `~/.config/environment.d/nimf.conf` instead, without `export`:

```bash
export GTK_IM_MODULE=nimf
export QT_IM_MODULE=nimf
export XMODIFIERS="@im=nimf"
```

Log out and log in again. `Ctrl+Space`, `Shift+Space` and the `Hangul` key switch between engines. Run `nimf-settings` to change the keys, the engines and the keyboard layout.

### GNOME on Wayland

Some Wayland apps send input only through GNOME, which passes it to IBus. JetBrains IDEs in Wayland mode, Chromium and Electron apps are examples. They ignore `GTK_IM_MODULE` and `QT_IM_MODULE`, so Nimf reaches them through its IBus engine. The engine is built when `ibus-1.0` is available.

Add Nimf as the only input source:

```bash
gsettings set org.gnome.desktop.input-sources sources "[('ibus', 'nimf')]"
```

You can also add it in **Settings → Keyboard → Input Sources → Other → Nimf**.

Keep `ibus-daemon` installed and enabled, because these apps depend on it. HamoniKR's `install` script disables it by default. If you ran that script, restore `/usr/bin/ibus-daemon` from `/usr/bin/ibus-daemon.bak`.

Switch languages with the Nimf hotkeys or the tray icon. If you add another GNOME input source, keys do not reach Nimf while that source is active.

### Tray icon

The tray icon needs a panel that supports StatusNotifierItem. Without one, as in i3bar or tint2, input still works and `nimf-settings` opens the settings.

GNOME needs the AppIndicator extension. The package is called `gnome-shell-extension-appindicator` on Fedora, Debian, Ubuntu and Arch Linux. Install it, log out and log in again, then turn the extension on in the GNOME Extensions app.

## Documentation

- [BUILD.md](BUILD.md): dependencies, configure options and debugging
- [DOCKER-BUILD.md](DOCKER-BUILD.md): package builds with Podman (Korean)
- [BENCHMARK.md](BENCHMARK.md): input latency compared with HamoniKR Nimf and other frameworks
- [docs/memory-safety.md](docs/memory-safety.md): ownership rules and sanitizer checks
- [tests/regression](tests/regression/README.md): package tests in sway and KWin

## Contributing

Open a pull request against `master` in this repository. If a problem also occurs in HamoniKR's release, report it to [hamonikr/nimf](https://github.com/hamonikr/nimf/issues) as well.

## Credits and license

Based on the work of the [HamoniKR Team](https://hamonikr.org) and the original [Nimf](https://gitlab.com/nimf-i18n/nimf) by Hodong Kim. You can support the HamoniKR Team on [Liberapay](https://liberapay.com/hamonikr/).

Nimf is licensed under the GNU Lesser General Public License, version 3 or later. See [COPYING](COPYING).
