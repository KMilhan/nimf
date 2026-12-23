# Nimf Input Method Framework

[![Build Status](https://github.com/KMilhan/nimf/actions/workflows/build.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimf/actions/workflows/build.yml)
[![Memory safety](https://github.com/KMilhan/nimf/actions/workflows/memory.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimf/actions/workflows/memory.yml)
[![Donate Liberapay](https://liberapay.com/assets/widgets/donate.svg)](https://ko.liberapay.com/hamonikr/)

![version](https://img.shields.io/badge/version-1.4.19-blue)
![toolkits](https://img.shields.io/badge/GTK-3%2F4-green)
![qt](https://img.shields.io/badge/Qt-6-green)
![arch](https://img.shields.io/badge/arch-x86__64%20%7C%20arm64-darkblue)
![ubuntu](https://img.shields.io/badge/Ubuntu-24.04%20%7C%2026.04-orange)
![debian](https://img.shields.io/badge/Debian-Bookworm%2FTrixie-brown)
![fedora](https://img.shields.io/badge/Fedora-43%2B-blue)
![opensuse](https://img.shields.io/badge/openSUSE-Leap%2016.1-green)
![archlinux](https://img.shields.io/badge/Arch-Rolling-blue)

**🇺🇸 English** | [🇰🇷 한국어](README-ko.md)

---

Nimf is a lightweight, fast and extensible input method framework for Korean, Japanese, and Chinese.

![nimf](docs/nimf.png)

## 📋 Table of Contents

- [About](#-about)
- [Key Features](#-key-features) 
- [Installation](#-installation)
- [Build from Source](#-build-from-source)
- [Contributing](#-contributing)

## 🎯 About

Nimf is maintained by the **HamoniKR Team** as a continuation of the original nimf project. This fork ensures the sustainability of this essential input method framework for Korean and multilingual text input on Linux systems.

### What's New
- **GTK4 UI and client stack**: `nimf-settings`, `nimf-candidate`, and `nimf-preedit-window` use GTK4; client modules support GTK3, GTK4, Qt6, and IBus
- **Pure D-Bus tray indicator**: `nimf-indicator` speaks `org.kde.StatusNotifierItem` and `com.canonical.dbusmenu` directly over GDBus
- **Wayland input-method v2**: supports `zwp_input_method_v2` and `zwp_virtual_keyboard_v1`, with fallback to `zwp_input_method_v1`
- **XKB modernization**: uses `libxkbregistry` and `libxkbfile` instead of `libxklavier`
- **Default engines**: Korean (libhangul), Japanese (anthy / mozc), and Chinese (librime); legacy m17n is disabled

## ⚡ Key Features

### 🌐 **Multilingual Input Support**
- **Korean**: Hangul input with `libhangul` (Dubeolsik, Sebeolsik, and custom layouts)
- **Japanese**: Hiragana, katakana, and kanji input with `anthy-unicode` / `anthy`, plus optional Mozc via `mozc_emacs_helper`
- **Chinese**: Traditional and simplified Chinese with `librime` (`RimeApi`)
- **Legacy m17n**: Available only with `--enable-nimf-m17n`; excluded from default support and validation

### 🖥️ **Platform Support**
- **Toolkits**: GTK3, GTK4, Qt6, IBus
- **Display Protocols**: X11 and Wayland (`zwp_input_method_v2` and `v1`)
- **Desktop Environments**: GNOME, KDE, XFCE, wlroots compositors, and others

### 🚀 **Performance & Usability**
- **Low overhead**: Small daemon footprint and fast startup
- **Desktop integration**: StatusNotifierItem system tray indicator and GTK4 settings application
- **Configurable**: Keyboard layouts, XKB options, and per-engine preferences

### 📦 **Supported Platforms**

| Architecture | Distributions |
|--------------|---------------|
| **x86_64** | Ubuntu 24.04 / 26.04, Debian 12 / 13, Fedora 43+, openSUSE Leap 16.1, Arch Linux |
| **arm64** | Ubuntu 24.04 / 26.04, Debian 12 / 13, Fedora 43+, openSUSE Leap 16.1, Arch Linux |

## 🚀 Installation

### Automatic Installation (Recommended)

Install the latest version with a single command on all supported distributions:

```bash
# Using curl
curl -fsSL https://raw.githubusercontent.com/hamonikr/nimf/master/install | sudo bash

# Or using wget  
wget -qO- https://raw.githubusercontent.com/hamonikr/nimf/master/install | sudo -E bash -
```

**This script automatically:**
- ✅ Detects your distribution and installs the appropriate package
- ✅ **Handles ibus conflicts** (disables ibus-daemon if present)  
- ✅ Configures environment variables for all desktop environments
- ✅ Sets Nimf as the default input method

### Manual Installation

For advanced users who prefer manual installation, download the appropriate package from [Releases](https://github.com/hamonikr/nimf/releases) and install using your distribution's package manager.

**Examples:**
```bash
# Ubuntu/Debian
sudo dpkg -i nimf_*.deb && sudo apt-get install -f

# Fedora/RHEL  
sudo dnf install nimf-*.rpm

# Arch Linux
sudo pacman -U nimf-*.pkg.tar.zst

# openSUSE
sudo zypper install nimf-*.rpm
```

**Note**: Manual installation requires additional configuration steps. The automatic installation script above is recommended for most users.

## ⚙️ Configuration

### GNOME Desktop Environment

On GNOME desktops (especially Fedora), you may need to install the **AppIndicator extension** to see the Nimf system tray icon:

```bash
# Fedora/RHEL
sudo dnf install gnome-shell-extension-appindicator

# Ubuntu/Debian
sudo apt install gnome-shell-extension-appindicator

# Arch Linux
sudo pacman -S gnome-shell-extension-appindicator
```

After installation:
1. Log out and log back in (or restart GNOME Shell with `Alt+F2` → `r`)
2. Enable the extension in **GNOME Extensions** app or via command line:
   ```bash
   gnome-extensions enable appindicatorsupport@rgcjonas.gmail.com
   ```
3. The Nimf icon should now appear in the system tray

Nimf shows its tray icon only through StatusNotifierItem. A panel without a
StatusNotifierItem host, such as an XEmbed-only tray in i3bar or tint2, shows no
icon. Input still works there, and `nimf-settings` opens the settings.

**Reference**: [How to use Nimf in GNOME](https://nimfsoft.art/support/how-to-use-nimf-in-gnome/)

### GNOME on Wayland

Some Wayland native apps send input only through GNOME, which passes it to
IBus. JetBrains IDEs in Wayland mode, Chromium, and Electron apps are examples.
These apps ignore `GTK_IM_MODULE` and `QT_IM_MODULE`, so Nimf reaches them
through its IBus engine (built when `ibus-1.0` is available).

Add Nimf as the only input source:

```bash
gsettings set org.gnome.desktop.input-sources sources "[('ibus', 'nimf')]"
```

Or add it in **Settings → Keyboard → Input Sources → Other → Nimf**.

Keep Nimf as the only input source and switch languages with Nimf hotkeys or
the tray icon. Another GNOME input source next to Nimf adds a second switching
layer, and keys stop reaching Nimf while that source is active.

## 🔧 Build from Source

### Quick Start

```bash
git clone --recurse-submodules https://github.com/hamonikr/nimf
cd nimf
NOCONFIGURE=1 ./autogen.sh
./configure --prefix=/usr/local
make -j "$(nproc)"
sudo make install
```

### Container-based Package Building with Podman (Recommended)

For cross-platform package building:

```bash
# Build for specific distributions
./scripts/build-docker.sh ubuntu.2604
./scripts/build-docker.sh ubuntu.2404
./scripts/build-docker.sh debian.trixie
./scripts/build-docker.sh fedora.latest
./scripts/build-docker.sh opensuse
./scripts/build-docker.sh arch

# Generated packages will be in dist/ folder
find dist/ -name "*.deb" -o -name "*.rpm" -o -name "*.pkg.tar.*"
```

**📚 Detailed Documentation:**
- **Podman builds**: [DOCKER-BUILD.md](DOCKER-BUILD.md)
- **Source builds**: [BUILD.md](BUILD.md)
- **Latency benchmarks**: [BENCHMARK.md](BENCHMARK.md)
- **Platform guides**: [Wiki](https://github.com/hamonikr/nimf/wiki)

## 🤝 Contributing

### Quick Links
- **🐛 Report Issues**: [GitHub Issues](https://github.com/hamonikr/nimf/issues)
- **💬 Community**: [HamoniKR Community](https://hamonikr.org)  
- **🔗 Additional Resources**: [Project Wiki](https://github.com/hamonikr/nimf/wiki)

### How to Contribute

1. **Fork** the repository
2. **Create** a feature branch (`git checkout -b feature/amazing-feature`)
3. **Commit** your changes (`git commit -m 'Add amazing feature'`)
4. **Push** to the branch (`git push origin feature/amazing-feature`)
5. **Open** a Pull Request

### License

This project is licensed under the **GNU Lesser General Public License v3.0**.

See the [LICENSE](LICENSE) file for details.

---

**Maintained by [HamoniKR Team](https://hamonikr.org)** 💙  
*Ensuring sustainable multilingual input for the Linux ecosystem*

