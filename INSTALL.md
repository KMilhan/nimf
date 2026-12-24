# Installing Nimfx

**English** | [한국어](INSTALL-ko.md)

There are three steps:

1. [Install the package](#1-install-the-package) of your distribution.
2. [Set up your desktop](#2-set-up-your-desktop), so that programs use Nimfx.
3. [Log in again and check](#3-log-in-again-and-check).

If you already use another input method, start with the section for it. It tells you what to save first and what to remove at the end.

- [Moving from Fcitx5](#moving-from-fcitx5)
- [Moving from IBus](#moving-from-ibus)
- [Moving from Nimf](#moving-from-nimf)

## 1. Install the package

There is no release to download yet, so you build the package yourself. On Ubuntu, Debian, Fedora and openSUSE, a script builds it in a Podman container and writes it to `dist/<target>/`. Your system gets only the finished package, not the build tools.

### Ubuntu and Debian

This example is for Ubuntu 24.04. For another release, replace `ubuntu.2404` in both places with the target from the table.

```bash
sudo apt install git podman
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh ubuntu.2404
sudo apt install ./dist/ubuntu.2404/nimfx_*.deb
```

| Release | x86_64 target | arm64 target |
|---|---|---|
| Ubuntu 22.04 | `ubuntu.2204` | |
| Ubuntu 24.04 | `ubuntu.2404` | `ubuntu.2404.arm64` |
| Ubuntu 26.04 | `ubuntu.2604` | `ubuntu.2604.arm64` |
| Debian 12 | `debian.bookworm` | `debian.bookworm.arm64` |
| Debian 13 | `debian.trixie` | `debian.trixie.arm64` |

To build an arm64 target on an x86_64 computer, run `./scripts/setup-multiarch.sh` once first.

### Fedora

```bash
sudo dnf install git podman
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh fedora.latest
sudo dnf install ./dist/fedora.latest/nimfx-[0-9]*.x86_64.rpm
```

The script builds for the newest Fedora release. On an older release, use the `rpmbuild` steps in [BUILD.md](BUILD.md#rpm-package).

On an arm64 computer, the target is `fedora.latest.arm64` and the file name ends in `aarch64.rpm`.

### openSUSE Leap 16.1

```bash
sudo zypper install git podman
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh opensuse
sudo zypper install --allow-unsigned-rpm ./dist/opensuse/nimfx-[0-9]*.x86_64.rpm
```

Your own build has no signature. Without `--allow-unsigned-rpm`, `zypper` stops and asks what to do.

On an arm64 computer, the target is `opensuse.arm64` and the file name ends in `aarch64.rpm`.

On Tumbleweed, use the `rpmbuild` steps in [BUILD.md](BUILD.md#rpm-package). Tumbleweed is not tested.

### Arch Linux

`makepkg` builds the package, so you do not need Podman.

```bash
sudo pacman -S --needed base-devel git
mkdir -p nimfx-build/src
cd nimfx-build
git clone https://github.com/KMilhan/nimfx src/nimfx
cp src/nimfx/PKGBUILD .
makepkg --noextract -si
```

`PKGBUILD` normally downloads a release tag, and this repository has no tag yet. `--noextract` makes `makepkg` use the source that you cloned.

For Japanese, also install `emacs-mozc` from the AUR. It contains `mozc_emacs_helper`, which Nimfx uses to talk to Mozc. The packages of the other distributions install it for you.

### Other distributions

Linux Mint, Pop!_OS, LMDE and other distributions based on Ubuntu or Debian can use the target of the release that they are based on. This command shows its name, for example `noble` for Ubuntu 24.04:

```bash
. /etc/os-release; echo "${UBUNTU_CODENAME:-${DEBIAN_CODENAME:-$VERSION_CODENAME}}"
```

These distributions are not tested.

Everywhere else, install the dependencies listed in [BUILD.md](BUILD.md#build-from-source) and build from source:

```bash
git clone https://github.com/KMilhan/nimfx
cd nimfx
NOCONFIGURE=1 ./autogen.sh
./configure --prefix=/usr/local
make -j "$(nproc)"
sudo make install
```

`./configure --help` lists the options, such as `--disable-x11` for a Wayland-only build.

### Chinese input data

Chinese input needs Rime schemas, which describe input methods such as Luna Pinyin. Ubuntu, Debian and Arch install a set together with Nimfx. On Fedora and openSUSE, install one yourself:

```bash
# Fedora
sudo dnf install brise

# openSUSE
sudo zypper install rime-schema-default
```

## 2. Set up your desktop

Set the environment variables and the start at login first. GNOME, KDE and sway on Wayland then need one more step. Other desktops, such as XFCE and Cinnamon, do not.

### Environment variables

GTK, Qt and X11 programs read `GTK_IM_MODULE`, `QT_IM_MODULE` and `XMODIFIERS` to find the input method. How you set them depends on your distribution.

| Distribution | What to do |
|---|---|
| Ubuntu 22.04 and 24.04, Debian | Run `im-config -n nimfx`. |
| Ubuntu 26.04 | Run `im-config -n nimfx`. Then turn on the switch described below, because `im-config` no longer sets the variables in Wayland sessions. |
| Fedora, openSUSE, Arch and others | Turn on the switch described below. |

The switch is in the settings window. Run `nimfx-settings` and turn on **Setup environment variables** on the first page. It creates `~/.config/environment.d/50-input.conf` and adds a line to `~/.xprofile`, so it covers both Wayland and X11 sessions.

### Start at login

The Ubuntu and Debian packages start Nimfx when you log in. On other distributions, register it yourself. Run this in the `nimfx` directory that you cloned (on Arch, `nimfx-build/src/nimfx`):

```bash
mkdir -p ~/.config/autostart
cp debian/nimfx-autostart.desktop ~/.config/autostart/
```

### GNOME on Wayland

Some Wayland programs ignore the variables and send input only through GNOME, which passes it to IBus. Chromium, Electron programs and JetBrains IDEs in Wayland mode do this, and so do programs that use Qt 6.7 or later. Nimfx reaches them through its own IBus engine.

Make Nimfx the only input source:

```bash
gsettings set org.gnome.desktop.input-sources sources "[('ibus', 'nimfx')]"
```

You can do the same in **Settings → Keyboard → Input Sources**. Add **Other → Nimfx** and remove the other sources. While another source is active, keys do not reach Nimfx.

Keep the `ibus` package installed. GNOME needs it to pass the input on.

### KDE Plasma 6 on Wayland

KDE also has programs that ignore the variables. KWin, the window manager of KDE, passes their input to one input method, which it starts itself. The package does not register Nimfx for this yet, so create the entry and select it:

```bash
mkdir -p ~/.local/share/applications
cat > ~/.local/share/applications/nimfx-kwin.desktop <<END
[Desktop Entry]
Type=Application
Name=Nimfx
Exec=nimfx --no-daemon
Icon=nimfx-logo
NoDisplay=true
X-KDE-Wayland-VirtualKeyboard=true
END
kwriteconfig6 --file kwinrc --group Wayland --key InputMethod \
    "$HOME/.local/share/applications/nimfx-kwin.desktop"
```

To undo this, choose **None** on the **Virtual Keyboard** page of the KDE System Settings.

### sway

Add this line to `~/.config/sway/config`:

```
exec nimfx
```

sway passes input to Nimfx directly, so Wayland programs work without the variables. X11 programs still need them. If sway does not get them from `environment.d`, export them in the script or shell profile that starts sway.

### Tray icon

The tray icon shows the current language. It needs a panel that supports StatusNotifierItem. Without one, as in i3bar or tint2, input still works and `nimfx-settings` opens the settings.

GNOME needs the AppIndicator extension. Ubuntu already includes it. On Debian, Fedora and Arch, install `gnome-shell-extension-appindicator`, log in again, and turn the extension on in the GNOME Extensions app. openSUSE Leap has no package for it.

## 3. Log in again and check

Log out and log in again. Then open a terminal and check the variables:

```bash
env | grep -E 'IM_MODULE|XMODIFIERS'
```

`GTK_IM_MODULE` and `QT_IM_MODULE` must be `nimfx`, and `XMODIFIERS` must be `@im=nimfx`. If one of them contains `fcitx` or `ibus`, an old setting is still active. [Finding old settings](#finding-old-settings) shows how to find it.

Two results look wrong but are normal. GNOME sets `QT_IM_MODULES=wayland;ibus` itself. In sway, the variables can be empty.

Now open a text editor and press one of these keys:

| Key | What it does |
|---|---|
| `Hangul` | Switches between English and Korean |
| `Ctrl+Space`, `Shift+Space` | Goes to the next language |
| `Ctrl+Alt+J` | Switches between English and Japanese |
| `Ctrl+Alt+R` | Switches between English and Chinese |

`nimfx-settings` changes these keys, the languages and the Korean keyboard layout.

### Switching only between English and Korean

`Ctrl+Space` and `Shift+Space` go through all languages in turn, so the second press gives you Japanese and not English. If you type only English and Korean, assign the key to Korean. This example does it for `Shift+Space`:

```bash
gsettings set org.nimfx.engines.nimfx-libhangul shortcuts-to-lang "['Hangul', '<Shift> space']"
gsettings set org.nimfx.engines.nimfx-libhangul shortcuts-to-sys "['Hangul', '<Shift> space']"
```

For `Ctrl+Space`, write `<Control> space`.

## Moving from Fcitx5

Nimfx has engines for Korean, Japanese (Mozc) and Chinese (Rime). If you use another Fcitx5 engine, such as Unikey or Chewing, Nimfx cannot replace it.

### Save your settings

Nimfx does not read the Fcitx5 settings. If you use a Korean layout other than Dubeolsik, look up its name:

```bash
grep Keyboard ~/.config/fcitx5/conf/hangul.conf
```

Mozc keeps its dictionary in `~/.config/mozc` for every input method, so there is nothing to copy. For Rime, close Fcitx5 and copy its files:

```bash
fcitx5-remote -e
mkdir -p ~/.config/nimfx
cp -r ~/.local/share/fcitx5/rime ~/.config/nimfx/
```

### Install Nimfx and remove Fcitx5

First follow steps 1 and 2 of this guide. Then remove Fcitx5:

```bash
# Ubuntu, Debian
sudo apt purge 'fcitx5*'

# Fedora
sudo dnf remove 'fcitx5*'

# openSUSE
sudo zypper remove 'fcitx5*'

# Arch
sudo pacman -Rns $(pacman -Qq | grep '^fcitx5')
```

On Fedora, do not skip this step. The package `fcitx5-autostart` sets the variables to `fcitx` for every user at login.

On Arch, remove `fcitx5-mozc` before you install `emacs-mozc`. Both contain Mozc and cannot be installed together.

Then follow [Finding old settings](#finding-old-settings) and log in again as in step 3.

### What is different

- In Fcitx5, `Ctrl+Space` turns the input method on and off. In Nimfx, it goes to the next language. See [Switching only between English and Korean](#switching-only-between-english-and-korean) to change this.
- Select your Korean layout in `nimfx-settings`. The layouts come from libhangul in both programs, so they have the same names.

## Moving from IBus

Nimfx has engines for Korean, Japanese (Mozc) and Chinese (Rime). If you use another IBus engine, such as `ibus-table` or `ibus-unikey`, Nimfx cannot replace it.

### Install Nimfx and copy your settings

First follow steps 1 and 2 of this guide. Do not remove the IBus engines yet, because the next command reads the settings of `ibus-hangul`. It copies the Korean layout:

```bash
gsettings set org.nimfx.engines.nimfx-libhangul get-method-infos \
    "$(gsettings get org.freedesktop.ibus.engine.hangul hangul-keyboard)"
```

Mozc keeps its dictionary in `~/.config/mozc` for every input method, so there is nothing to copy. For Rime, copy the files:

```bash
mkdir -p ~/.config/nimfx
cp -r ~/.config/ibus/rime ~/.config/nimfx/
```

### Remove the IBus engines

Remove the engines that you no longer need, for example `ibus-hangul`:

```bash
# Ubuntu, Debian
sudo apt purge ibus-hangul

# Fedora
sudo dnf remove --no-autoremove ibus-hangul

# openSUSE
sudo zypper remove ibus-hangul

# Arch
sudo pacman -R ibus-hangul
```

These commands leave the `ibus` package itself in place. On GNOME, do not remove it. [GNOME on Wayland](#gnome-on-wayland) explains why. On other desktops, you can remove it too if no other package needs it.

Then follow [Finding old settings](#finding-old-settings) and log in again as in step 3.

### What is different

- In `ibus-hangul`, `Shift+Space` switches between English and Korean. In Nimfx, it goes to the next language. See [Switching only between English and Korean](#switching-only-between-english-and-korean) to change this.
- On GNOME, `Super+Space` no longer switches languages, because Nimfx is the only input source. Use the Nimfx keys or the tray icon.

## Moving from Nimf

You cannot have Nimf and Nimfx installed at the same time. What happens to Nimf depends on how you install Nimfx:

| Installation | Nimf |
|---|---|
| `apt` | Removed. Its configuration files stay in `/etc` until you run `sudo apt purge nimf`. |
| `dnf`, `zypper` | Removed. |
| `pacman`, `makepkg -si` | `pacman` asks whether to remove it. Answer `y`. With any other answer, it installs nothing. |
| `make install` | Stops with an error. Uninstall Nimf first. |

Nimfx does not read the settings of Nimf. After step 1, copy your settings and your Rime files:

```bash
dconf dump /org/nimf/ | sed 's/nimf/nimfx/g' | dconf load /org/nimfx/
mkdir -p ~/.config/nimfx
test ! -d ~/.config/nimf || cp -r ~/.config/nimf/. ~/.config/nimfx/
```

Commands and input modules also have new names. Follow step 2 again, even if Nimf worked before. If **Setup environment variables** is already on in `nimfx-settings`, turn it off and on again.

HamoniKR's `install` script disables `ibus-daemon` by default. If you ran that script, restore `/usr/bin/ibus-daemon` from `/usr/bin/ibus-daemon.bak`, because GNOME needs it.

## Finding old settings

An old line in one of your own files can still select Fcitx5, IBus or Nimf after you remove the package. This command shows such lines:

```bash
grep -rnE 'fcitx|ibus|nimf([^x]|$)' /etc/environment ~/.profile ~/.bash_profile \
    ~/.bashrc ~/.zprofile ~/.zshrc ~/.xprofile ~/.xinitrc ~/.xinputrc \
    ~/.pam_environment ~/.config/environment.d ~/.config/autostart 2>/dev/null
```

Delete the lines that set `GTK_IM_MODULE`, `QT_IM_MODULE`, `XMODIFIERS` or `INPUT_METHOD`, and the lines that start the old input method. You need `sudo` to edit `/etc/environment`. If the command shows a file in `~/.config/autostart`, delete that file.

`im-config` on Ubuntu and Debian does not change a `~/.xinputrc` that you wrote yourself. It says that the file is "manually managed". Delete the file and run `im-config -n nimfx` again.

Files in `~/.config/environment.d` are read in alphabetical order, and the last one wins. As a result, a file such as `fcitx5.conf` overrides the `50-input.conf` of Nimfx.

## What is not tested

- Snap and Flatpak programs. They do not see the input modules that Nimfx installs on the system.
- arm64 packages. The [regression tests](tests/regression/README.md) cover x86_64 only.
