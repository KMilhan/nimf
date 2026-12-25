# Installing Nimfx

**English** | [한국어](INSTALL-ko.md)

There are three steps:

1. [Install the package](#1-install-the-package) of your distribution.
2. [Set up your desktop](#2-set-up-your-desktop), so that programs use Nimfx.
3. [Log in again and check](#3-log-in-again-and-check).

If you already use another input method, start with the section for it. It tells you what to save first and what to remove at the end.

Each section gives the order for its own move. Read it first. Do not remove the old input method before the section says to.

- [Moving from Fcitx5](#moving-from-fcitx5)
- [Moving from IBus](#moving-from-ibus)
- [Moving from Nimf](#moving-from-nimf)

## 1. Install the package

There is no release to download yet, so you build the package yourself. On Ubuntu, Debian, Fedora and openSUSE, a script builds it in a Podman container and writes it to `dist/<target>/`. Your system gets only the finished package, not the build tools. A *target* is the name the script uses to pick the container and the output directory.

### Ubuntu and Debian

This example is for Ubuntu 24.04. For another release, replace `ubuntu.2404` in both places with the target from the table. The first `ubuntu.2404` is the build target. The second is the output directory under `dist/`.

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

An empty cell in the arm64 column means the table has no arm64 target for that release.

### Fedora

```bash
sudo dnf install git podman
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh fedora.latest
sudo dnf install ./dist/fedora.latest/nimfx-[0-9]*.x86_64.rpm
```

The script builds for the newest Fedora release. On an older release, use the `rpmbuild` steps in [BUILD.md](BUILD.md#rpm-package).

On an arm64 computer, use `fedora.latest.arm64` as the target. In the install command, replace `fedora.latest` with `fedora.latest.arm64` and `.x86_64.rpm` with `.aarch64.rpm`.

### openSUSE Leap 16.1

```bash
sudo zypper install git podman
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh opensuse
sudo zypper install --allow-unsigned-rpm ./dist/opensuse/nimfx-[0-9]*.x86_64.rpm
```

Your own build has no signature. Without `--allow-unsigned-rpm`, `zypper` stops and asks what to do.

On an arm64 computer, use `opensuse.arm64` as the target. In the install command, replace `opensuse` with `opensuse.arm64` and `.x86_64.rpm` with `.aarch64.rpm`.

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

The clone goes to `src/nimfx` under `nimfx-build`. The `PKGBUILD` goes to `nimfx-build` itself. Run `makepkg` from `nimfx-build`.

For Japanese, also install `emacs-mozc` from the AUR. It contains `mozc_emacs_helper`, which Nimfx uses to talk to Mozc. The packages of the other distributions install it for you.

### Other distributions

Linux Mint, Pop!_OS, LMDE and other distributions based on Ubuntu or Debian can use the target of the release that they are based on. This command shows the name of that base release, for example `noble` for Ubuntu 24.04:

```bash
. /etc/os-release; echo "${UBUNTU_CODENAME:-${DEBIAN_CODENAME:-$VERSION_CODENAME}}"
```

Find the base release in the Ubuntu and Debian table above. Use the target in its row.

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

Chinese input needs Rime schemas, which describe input methods such as Luna Pinyin. Ubuntu, Debian and Arch install a set together with Nimfx. On Fedora and openSUSE, install one yourself after step 1. Each package below provides Rime schemas:

```bash
# Fedora
sudo dnf install brise

# openSUSE
sudo zypper install rime-schema-default
```

## 2. Set up your desktop

Use the first table for your distribution. Then use the second table for your desktop. The tray icon is optional. Input works without it.

| Your setup | Environment variables | Start at login |
|---|---|---|
| Ubuntu 22.04 and 24.04, Debian | `im-config -n nimfx` | The package already starts Nimfx. |
| Ubuntu 26.04 | `im-config -n nimfx`, then turn on **Setup environment variables** in `nimfx-settings` | The package already starts Nimfx. |
| Fedora, openSUSE, Arch and others | Turn on **Setup environment variables** in `nimfx-settings` | Copy the autostart file below. |

| Desktop | Extra step |
|---|---|
| GNOME on Wayland | Make Nimfx the only input source. |
| KDE Plasma on Wayland | Create the KWin entry and select it. |
| Cinnamon on Wayland | Make Nimfx the only input source. |
| sway, labwc, Hyprland and Wayfire | Start Nimfx from the config file of the compositor. |
| Other desktops, such as XFCE, MATE, LXQt, Budgie, COSMIC and niri | No extra step. |

### Environment variables

GTK, Qt and X11 programs read `GTK_IM_MODULE`, `QT_IM_MODULE` and `XMODIFIERS` to find the input method. How you set them depends on your distribution.

Do only the row for your distribution.

| Distribution | What to do |
|---|---|
| Ubuntu 22.04 and 24.04, Debian | Run `im-config -n nimfx`. |
| Ubuntu 26.04 | Run `im-config -n nimfx`. Then turn on the switch described below, because `im-config` no longer sets the variables in Wayland sessions. |
| Fedora, openSUSE, Arch and others | Turn on the switch described below. |

The switch is the on/off control in the settings window. Run `nimfx-settings` and turn on **Setup environment variables** on the first page. The program then changes these files in your home directory:

| File | When it is used |
|---|---|
| `~/.config/environment.d/50-input.conf` | Wayland sessions |
| `~/.xprofile` | X11 sessions |
| `~/.config/imsettings/xinputrc` | X11 sessions on Fedora. A tool named `imsettings` sets the variables there. If you wrote this file yourself, your version stays as `xinputrc.bak`. |
| `~/.xim` | X11 sessions on openSUSE |

### Start at login

The Ubuntu and Debian packages start Nimfx when you log in. On other distributions, register it yourself. Run this in the `nimfx` directory that you cloned (on Arch, `nimfx-build/src/nimfx`):

```bash
mkdir -p ~/.config/autostart
cp debian/nimfx-autostart.desktop ~/.config/autostart/
```

### GNOME on Wayland

Some Wayland programs ignore the variables. They send input only through GNOME. GNOME passes that input to IBus. Chromium, Electron programs and JetBrains IDEs in Wayland mode do this. Programs that use Qt 6.7 or later do this too. Nimfx reaches them through its own IBus engine.

Make Nimfx the only input source:

```bash
gsettings set org.gnome.desktop.input-sources sources "[('ibus', 'nimfx')]"
```

You can do the same in **Settings → Keyboard → Input Sources**. Add **Other → Nimfx** and remove the other sources. While another source is active, keys do not reach Nimfx.

Keep the `ibus` package installed. GNOME needs it to pass the input on.

### Cinnamon on Wayland

Cinnamon passes input to IBus in the same way as GNOME. Without this step, only the programs that read the variables use Nimfx. Make Nimfx the only input source:

```bash
gsettings set org.cinnamon.desktop.input-sources sources "[('ibus', 'nimfx')]"
```

Keep the `ibus` package installed here too. The X11 session of Cinnamon does not need this step.

### KDE Plasma on Wayland

KDE also has programs that ignore the variables. KWin, the window manager of KDE, passes their input to one input method. KWin starts that input method itself. The package does not register Nimfx for this yet. The commands below create a desktop entry that starts Nimfx. They then tell KWin to use that entry:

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
kwriteconfig=$(command -v kwriteconfig6 || command -v kwriteconfig5)
"$kwriteconfig" --file kwinrc --group Wayland --key InputMethod \
    "$HOME/.local/share/applications/nimfx-kwin.desktop"
```

To undo this, choose **None** on the **Virtual Keyboard** page of the KDE System Settings.

### sway, labwc, Hyprland and Wayfire

These compositors do not read `~/.config/autostart` themselves. Start Nimfx from their own config file:

| Compositor | File | What to add |
|---|---|---|
| sway | `~/.config/sway/config` | `exec nimfx` |
| labwc | `~/.config/labwc/autostart` | `nimfx &` |
| Hyprland | `~/.config/hypr/hyprland.lua` | The Lua lines below |
| Wayfire | `~/.config/wayfire.ini` | The section below, and `input-method-v1` in the `plugins` list |

For Hyprland:

```lua
hl.on("hyprland.start", function ()
    hl.exec_cmd("nimfx")
end)
```

Older versions of Hyprland use `hyprland.conf`. Add `exec-once = nimfx` there.

For Wayfire:

```ini
[autostart]
nimfx = nimfx
```

The `input-method-v1` plugin lets Wayfire pass input to Nimfx. It is off by default. The `enable_input_method_v2` option of Wayfire did not work in our test.

These compositors pass input to Nimfx directly, so most Wayland programs work without the variables. X11 programs and Qt 5 programs still need them. [Step 3](#3-log-in-again-and-check) shows how to check them.

### Tray icon

The tray icon shows the current language. It needs a panel that supports StatusNotifierItem. Without one, as in i3bar or tint2, input still works and `nimfx-settings` opens the settings.

GNOME needs the AppIndicator extension. Ubuntu already includes it. On Debian, Fedora and Arch, install `gnome-shell-extension-appindicator`, log in again, and turn the extension on in the GNOME Extensions app. openSUSE Leap has no package for it.

## 3. Log in again and check

Log out and log in again. Then open a terminal and check the variables:

```bash
env | grep -E 'IM_MODULE|XMODIFIERS'
```

`GTK_IM_MODULE` and `QT_IM_MODULE` must be `nimfx`. `XMODIFIERS` must be `@im=nimfx`. If one of these three contains `fcitx` or `ibus`, an old setting is still active. [Finding old settings](#finding-old-settings) shows how to find it.

Two results look wrong but are normal. GNOME sets `QT_IM_MODULES=wayland;ibus` itself. That line uses the plural name `QT_IM_MODULES`, not `QT_IM_MODULE`. Do not treat it as an old setting. In sway, labwc and similar Wayland sessions, the variables can be empty. Most Wayland programs work without them.

X11 programs and Qt 5 programs need the variables. If they are empty, load them in `~/.profile`:

```bash
cat >> ~/.profile <<'END'
export $(/usr/lib/systemd/user-environment-generators/30-systemd-environment-d-generator)
END
```

If you use bash and have a `~/.bash_profile`, add the line to that file instead, because bash then ignores `~/.profile`.

If a key in the table below does nothing, check the variables again. Then use [Finding old settings](#finding-old-settings).

Now open a text editor and press one of these keys:

| Key | What it does |
|---|---|
| `Hangul` | Switches between English and Korean |
| `Ctrl+Space`, `Shift+Space` | Goes to the next language |
| `Ctrl+Alt+J` | Switches between English and Japanese |
| `Ctrl+Alt+R` | Switches between English and Chinese |

`nimfx-settings` changes these keys, the languages and the Korean keyboard layout.

### Switching only between English and Korean

`Ctrl+Space` and `Shift+Space` go through all languages in turn. If Japanese is enabled, the second press gives you Japanese and not English. If you type only English and Korean, assign the key to Korean. This example does it for `Shift+Space`:

```bash
gsettings set org.nimfx.engines.nimfx-libhangul shortcuts-to-lang "['Hangul', '<Shift> space']"
gsettings set org.nimfx.engines.nimfx-libhangul shortcuts-to-sys "['Hangul', '<Shift> space']"
```

The first line adds the key to Korean. The second line adds the same key to the system language. Pressing the key then switches between the two.

For `Ctrl+Space`, write `<Control> space`.

### Password fields

In a password field, Nimfx types with the system keyboard, and the tray icon shows this. The language keys do nothing there. When you leave the field, your language comes back.

This also works when `sudo`, `su` or `ssh` asks for a password in GNOME Terminal, Ptyxis or another terminal that uses the VTE library. `GTK_IM_MODULE` must be `nimfx` for this. The tray icon changes when you type the first letter of the password.

In the cases below, Nimfx cannot see that a password is needed. Switch to English yourself:

- Other terminals, such as Konsole, kitty, foot and Alacritty
- Password prompts inside tmux, or on another computer that you reach through `ssh`
- Programs that `sudo` starts, such as `sudo passwd` (the password of `sudo` itself works)
- Programs that use XIM

## Moving from Fcitx5

Do the steps in this order:

1. Save your settings.
2. Do steps 1 and 2 of this guide.
3. Remove Fcitx5.
4. Use [Finding old settings](#finding-old-settings) and log in again as in step 3.

Nimfx has engines for Korean, Japanese (Mozc) and Chinese (Rime). If you use another Fcitx5 engine, such as Unikey or Chewing, Nimfx cannot replace it.

### Save your settings

Nimfx does not read the Fcitx5 settings. If you use a Korean layout other than Dubeolsik, look up its name:

```bash
grep Keyboard ~/.config/fcitx5/conf/hangul.conf
```

Mozc keeps its dictionary in `~/.config/mozc` for every input method, so there is nothing to copy. For Rime, close Fcitx5 and copy its files. Do this before you remove Fcitx5:

```bash
fcitx5-remote -e
mkdir -p ~/.config/nimfx
cp -r ~/.local/share/fcitx5/rime ~/.config/nimfx/
```

### Install Nimfx, then remove Fcitx5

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

Do the steps in this order:

1. Do steps 1 and 2 of this guide.
2. Copy your settings. Do this before you remove the IBus engines.
3. Remove the IBus engines.
4. Use [Finding old settings](#finding-old-settings) and log in again as in step 3.

Nimfx has engines for Korean, Japanese (Mozc) and Chinese (Rime). If you use another IBus engine, such as `ibus-table` or `ibus-unikey`, Nimfx cannot replace it.

### Install Nimfx and copy your settings

First follow steps 1 and 2 of this guide. Do not remove the IBus engines yet, because the next command reads the settings of `ibus-hangul`. It copies the Korean layout:

```bash
gsettings set org.nimfx.engines.nimfx-libhangul get-method-infos \
    "$(gsettings get org.freedesktop.ibus.engine.hangul hangul-keyboard)"
```

The command reads the layout from `ibus-hangul` and writes the same value to the Nimfx Korean engine.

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

Do the steps in this order:

1. Install Nimfx. The table below shows what happens to Nimf.
2. Copy your settings and your Rime files.
3. Do step 2 of this guide again, even if Nimf worked before.
4. Log in again as in step 3.

You cannot have Nimf and Nimfx installed at the same time. What happens to Nimf depends on how you install Nimfx:

| Installation | Nimf |
|---|---|
| `apt` | Removed. Its configuration files stay in `/etc` until you run `sudo apt purge nimf`. |
| `dnf`, `zypper` | Removed. |
| `pacman`, `makepkg -si` | `pacman` asks whether to remove it. Answer `y`. With any other answer, it installs nothing. |
| `make install` | Stops with an error. Uninstall Nimf first. |

Nimfx does not read the settings of Nimf. After step 1, copy your settings and your Rime files. The first command copies the dconf settings from `/org/nimf/` to `/org/nimfx/` and changes the names. The second command copies the Rime files only if `~/.config/nimf` exists:

```bash
dconf dump /org/nimf/ | sed 's/nimf/nimfx/g' | dconf load /org/nimfx/
mkdir -p ~/.config/nimfx
test ! -d ~/.config/nimf || cp -r ~/.config/nimf/. ~/.config/nimfx/
```

Commands and input modules also have new names. Follow step 2 again, even if Nimf worked before. If you turned on **Setup environment variables** in the settings of Nimf, turn it on in `nimfx-settings` too. This replaces the old setting.

HamoniKR's `install` script disables `ibus-daemon` by default. If you ran that script, restore `/usr/bin/ibus-daemon` from `/usr/bin/ibus-daemon.bak`. GNOME needs `ibus-daemon`.

## Finding old settings

An old line in one of your own files can still select Fcitx5, IBus or Nimf after you remove the package. Run the command below. It shows such lines:

```bash
grep -rnE 'fcitx|ibus|nimf([^x]|$)' /etc/environment ~/.profile ~/.bash_profile \
    ~/.bashrc ~/.zprofile ~/.zshrc ~/.xprofile ~/.xim ~/.xinitrc ~/.xinputrc \
    ~/.pam_environment ~/.config/environment.d ~/.config/autostart 2>/dev/null
```

The pattern `nimf([^x]|$)` matches `nimf` followed by a character other than `x`, or at the end of a word. It does not match `nimfx` itself.

Delete the lines that set `GTK_IM_MODULE`, `QT_IM_MODULE`, `XMODIFIERS` or `INPUT_METHOD`. Delete the lines that start the old input method too. You need `sudo` to edit `/etc/environment`. If the command shows a file in `~/.config/autostart`, delete that file.

`im-config` on Ubuntu and Debian does not change a `~/.xinputrc` that you wrote yourself. It says that the file is "manually managed". Delete the file and run `im-config -n nimfx` again.

Files in `~/.config/environment.d` are read in alphabetical order. The last file wins. A file such as `fcitx5.conf` therefore overrides the `50-input.conf` of Nimfx.

## What is not tested

- Snap and Flatpak programs. They do not see the input modules that Nimfx installs on the system.
- The steps for Cinnamon, labwc, Hyprland and Wayfire. The regression tests do not cover them. They worked when we tried them on Arch Linux in December 2026.
- arm64 packages. The table above lists arm64 targets, but the [regression tests](tests/regression/README.md) cover x86_64 only.
