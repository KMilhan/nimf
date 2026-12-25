# Nimfx 설치

[English](INSTALL.md) | **한국어**

설치는 세 단계입니다.

1. 배포판에 맞는 [패키지를 설치](#1-패키지-설치)합니다.
2. 프로그램이 Nimfx를 쓰도록 [데스크톱을 설정](#2-데스크톱-설정)합니다.
3. [다시 로그인해서 확인](#3-다시-로그인해서-확인)합니다.

이미 다른 입력기를 쓰고 있다면 해당하는 절부터 읽어 주세요. 미리 저장해 둘 설정과 마지막에 지울 패키지가 적혀 있습니다.

각 절마다 이동 순서를 적어 두었습니다. 먼저 해당 절을 읽어 주세요. 해당 절이 지시하기 전에 예전 입력기를 지우지 마세요.

- [Fcitx5에서 옮기기](#fcitx5에서-옮기기)
- [IBus에서 옮기기](#ibus에서-옮기기)
- [Nimf에서 옮기기](#nimf에서-옮기기)

## 1. 패키지 설치

아직 내려받을 수 있는 릴리스가 없으므로 패키지를 직접 빌드합니다. Ubuntu, Debian, Fedora, openSUSE에서는 스크립트가 Podman 컨테이너 안에서 빌드하고 결과를 `dist/<대상>/`에 저장합니다. 빌드 도구는 컨테이너 안에만 설치되므로 시스템에는 완성된 패키지만 들어갑니다. *대상*은 스크립트가 쓸 컨테이너와 결과 디렉터리를 고를 때 쓰는 이름입니다.

### Ubuntu, Debian

아래는 Ubuntu 24.04의 예입니다. 다른 버전에서는 두 곳의 `ubuntu.2404`를 표에 있는 대상 이름으로 바꿉니다. 첫 번째 `ubuntu.2404`는 빌드 대상입니다. 두 번째는 `dist/` 아래의 결과 디렉터리입니다.

```bash
sudo apt install git podman
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh ubuntu.2404
sudo apt install ./dist/ubuntu.2404/nimfx_*.deb
```

| 버전 | x86_64 대상 | arm64 대상 |
|---|---|---|
| Ubuntu 22.04 | `ubuntu.2204` | |
| Ubuntu 24.04 | `ubuntu.2404` | `ubuntu.2404.arm64` |
| Ubuntu 26.04 | `ubuntu.2604` | `ubuntu.2604.arm64` |
| Debian 12 | `debian.bookworm` | `debian.bookworm.arm64` |
| Debian 13 | `debian.trixie` | `debian.trixie.arm64` |

x86_64 컴퓨터에서 arm64 대상을 빌드하려면 먼저 `./scripts/setup-multiarch.sh`를 한 번 실행합니다.

arm64 열에 빈 칸이 있으면, 그 버전에는 arm64 대상이 표에 없습니다.

### Fedora

```bash
sudo dnf install git podman
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh fedora.latest
sudo dnf install ./dist/fedora.latest/nimfx-[0-9]*.x86_64.rpm
```

스크립트는 가장 최신 Fedora용으로 빌드합니다. 그보다 오래된 Fedora에서는 [BUILD.md](BUILD.md#rpm-package)의 `rpmbuild` 절차를 따릅니다.

arm64 컴퓨터에서는 대상을 `fedora.latest.arm64`로 씁니다. 설치 명령에서는 `fedora.latest`를 `fedora.latest.arm64`로, `.x86_64.rpm`을 `.aarch64.rpm`으로 바꿉니다.

### openSUSE Leap 16.1

```bash
sudo zypper install git podman
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh opensuse
sudo zypper install --allow-unsigned-rpm ./dist/opensuse/nimfx-[0-9]*.x86_64.rpm
```

직접 빌드한 패키지에는 서명이 없습니다. `--allow-unsigned-rpm`을 빼면 `zypper`가 설치를 멈추고 어떻게 할지 묻습니다.

arm64 컴퓨터에서는 대상을 `opensuse.arm64`로 씁니다. 설치 명령에서는 `opensuse`를 `opensuse.arm64`로, `.x86_64.rpm`을 `.aarch64.rpm`으로 바꿉니다.

Tumbleweed에서는 [BUILD.md](BUILD.md#rpm-package)의 `rpmbuild` 절차를 따릅니다. Tumbleweed는 테스트하지 않았습니다.

### Arch Linux

`makepkg`로 빌드하므로 Podman이 필요 없습니다.

```bash
sudo pacman -S --needed base-devel git
mkdir -p nimfx-build/src
cd nimfx-build
git clone https://github.com/KMilhan/nimfx src/nimfx
cp src/nimfx/PKGBUILD .
makepkg --noextract -si
```

`PKGBUILD`는 원래 릴리스 태그를 내려받는데, 이 저장소에는 아직 태그가 없습니다. `--noextract`를 주면 방금 받은 소스로 빌드합니다.

복제한 소스는 `nimfx-build` 아래의 `src/nimfx`에 들어갑니다. `PKGBUILD`는 `nimfx-build` 자체에 들어갑니다. `makepkg`는 `nimfx-build`에서 실행합니다.

일본어를 입력하려면 AUR의 `emacs-mozc`도 설치합니다. Nimfx가 Mozc와 통신할 때 쓰는 `mozc_emacs_helper`가 들어 있습니다. 다른 배포판의 패키지는 이 프로그램을 함께 설치합니다.

### 그 밖의 배포판

Linux Mint, Pop!_OS, LMDE처럼 Ubuntu나 Debian을 바탕으로 만든 배포판에서는 바탕이 되는 버전의 대상을 씁니다. 다음 명령이 바탕이 되는 버전의 이름을 보여 줍니다. 예를 들어 Ubuntu 24.04라면 `noble`이 나옵니다.

```bash
. /etc/os-release; echo "${UBUNTU_CODENAME:-${DEBIAN_CODENAME:-$VERSION_CODENAME}}"
```

위 Ubuntu와 Debian 표에서 바탕이 되는 버전을 찾습니다. 그 행에 있는 대상을 씁니다.

이런 배포판에서는 테스트하지 않았습니다.

나머지 배포판에서는 [BUILD.md](BUILD.md#build-from-source)에 적힌 의존성을 설치하고 소스에서 빌드합니다.

```bash
git clone https://github.com/KMilhan/nimfx
cd nimfx
NOCONFIGURE=1 ./autogen.sh
./configure --prefix=/usr/local
make -j "$(nproc)"
sudo make install
```

`./configure --help`에서 전체 옵션을 볼 수 있습니다. 예를 들어 `--disable-x11`은 Wayland 전용으로 빌드합니다.

### 중국어 입력 데이터

중국어를 입력하려면 병음 같은 입력 방식을 정의한 Rime 스키마가 필요합니다. Ubuntu, Debian, Arch에서는 Nimfx와 함께 설치됩니다. Fedora와 openSUSE에서는 1단계를 마친 뒤 직접 설치합니다. 아래 패키지는 각각 Rime 스키마를 제공합니다.

```bash
# Fedora
sudo dnf install brise

# openSUSE
sudo zypper install rime-schema-default
```

## 2. 데스크톱 설정

먼저 배포판 표를 봅니다. 그다음 데스크톱 표를 봅니다. 트레이 아이콘은 선택 사항입니다. 아이콘이 없어도 입력은 됩니다.

| 사용 환경 | 환경 변수 | 자동 시작 |
|---|---|---|
| Ubuntu 22.04와 24.04, Debian | `im-config -n nimfx` | 패키지가 Nimfx를 시작합니다. |
| Ubuntu 26.04 | `im-config -n nimfx`를 실행한 뒤 `nimfx-settings`에서 **환경 변수 설정**을 켭니다. | 패키지가 Nimfx를 시작합니다. |
| Fedora, openSUSE, Arch, 그 밖의 배포판 | `nimfx-settings`에서 **환경 변수 설정**을 켭니다. | 아래 자동 시작 파일을 복사합니다. |

| 데스크톱 | 추가 단계 |
|---|---|
| GNOME Wayland | 입력 소스를 Nimfx 하나로 지정합니다. |
| KDE Plasma Wayland | KWin 항목을 만들고 선택합니다. |
| Cinnamon Wayland | 입력 소스를 Nimfx 하나로 지정합니다. |
| sway, labwc, Hyprland, Wayfire | 컴포지터 설정 파일에서 Nimfx를 시작합니다. |
| XFCE, MATE, LXQt, Budgie, COSMIC, niri 같은 다른 데스크톱 | 추가 단계가 없습니다. |

### 환경 변수

GTK, Qt, X11 프로그램은 `GTK_IM_MODULE`, `QT_IM_MODULE`, `XMODIFIERS`를 읽어 입력기를 찾습니다. 설정 방법은 배포판마다 다릅니다.

자신의 배포판 행만 실행합니다.

| 배포판 | 할 일 |
|---|---|
| Ubuntu 22.04와 24.04, Debian | `im-config -n nimfx`를 실행합니다. |
| Ubuntu 26.04 | `im-config -n nimfx`를 실행한 다음 아래에서 설명하는 스위치도 켭니다. 이 버전의 `im-config`는 Wayland 세션에 변수를 설정하지 않습니다. |
| Fedora, openSUSE, Arch, 그 밖의 배포판 | 아래에서 설명하는 스위치를 켭니다. |

스위치는 설정 창에서 켜고 끄는 항목입니다. `nimfx-settings`를 실행하고 첫 화면에서 **환경 변수 설정**을 켭니다. 그러면 프로그램이 홈 디렉터리에서 다음 파일을 바꿉니다.

| 파일 | 쓰이는 곳 |
|---|---|
| `~/.config/environment.d/50-input.conf` | Wayland 세션 |
| `~/.xprofile` | X11 세션 |
| `~/.config/imsettings/xinputrc` | Fedora의 X11 세션. 여기서는 `imsettings`라는 도구가 변수를 정합니다. 직접 작성한 파일이 있었다면 `xinputrc.bak`으로 남습니다. |
| `~/.xim` | openSUSE의 X11 세션 |

### 자동 시작

Ubuntu와 Debian 패키지는 로그인할 때 Nimfx를 시작합니다. 다른 배포판에서는 직접 등록합니다. 내려받은 `nimfx` 디렉터리에서 실행합니다. Arch에서는 `nimfx-build/src/nimfx`입니다.

```bash
mkdir -p ~/.config/autostart
cp debian/nimfx-autostart.desktop ~/.config/autostart/
```

### GNOME Wayland

일부 Wayland 프로그램은 환경 변수를 쓰지 않습니다. 이 프로그램들은 입력을 GNOME에만 보냅니다. GNOME은 그 입력을 IBus로 넘깁니다. Chromium, Electron 프로그램, Wayland 모드의 JetBrains IDE가 그렇습니다. Qt 6.7 이상을 쓰는 프로그램도 그렇습니다. Nimfx는 자체 IBus 엔진으로 이 프로그램들에 입력을 전달합니다.

입력 소스를 Nimfx 하나로 지정합니다.

```bash
gsettings set org.gnome.desktop.input-sources sources "[('ibus', 'nimfx')]"
```

**설정 → 키보드 → 입력 소스**에서 해도 됩니다. **기타 → Nimfx**를 추가하고 나머지 소스를 지웁니다. 다른 소스가 선택된 동안에는 키가 Nimfx에 전달되지 않습니다.

`ibus` 패키지는 지우지 마세요. GNOME이 입력을 넘길 때 필요합니다.

### Cinnamon Wayland

Cinnamon도 GNOME처럼 입력을 IBus로 넘깁니다. 이 단계를 건너뛰면 환경 변수를 읽는 프로그램에서만 Nimfx를 쓸 수 있습니다. 입력 소스를 Nimfx 하나로 지정합니다.

```bash
gsettings set org.cinnamon.desktop.input-sources sources "[('ibus', 'nimfx')]"
```

여기에서도 `ibus` 패키지는 지우지 마세요. Cinnamon의 X11 세션에는 이 단계가 필요 없습니다.

### KDE Plasma Wayland

KDE에도 환경 변수를 쓰지 않는 프로그램이 있습니다. KDE의 창 관리자인 KWin은 이런 프로그램의 입력을 입력기 하나에만 전달합니다. KWin이 그 입력기를 직접 실행합니다. 아직 패키지가 Nimfx를 여기에 등록하지 않았습니다. 아래 명령은 Nimfx를 시작하는 데스크톱 항목을 만듭니다. 그다음 KWin이 그 항목을 쓰도록 지정합니다.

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

되돌리려면 KDE 시스템 설정의 **가상 키보드** 화면에서 **없음**을 선택합니다.

### sway, labwc, Hyprland, Wayfire

이 컴포지터들은 `~/.config/autostart`를 스스로 읽지 않습니다. 각자의 설정 파일에서 Nimfx를 시작합니다.

| 컴포지터 | 파일 | 추가할 내용 |
|---|---|---|
| sway | `~/.config/sway/config` | `exec nimfx` |
| labwc | `~/.config/labwc/autostart` | `nimfx &` |
| Hyprland | `~/.config/hypr/hyprland.lua` | 아래 Lua 코드 |
| Wayfire | `~/.config/wayfire.ini` | 아래 섹션, 그리고 `plugins` 목록에 `input-method-v1` |

Hyprland:

```lua
hl.on("hyprland.start", function ()
    hl.exec_cmd("nimfx")
end)
```

Hyprland 예전 버전은 `hyprland.conf`를 씁니다. 그 파일에는 `exec-once = nimfx`를 추가합니다.

Wayfire:

```ini
[autostart]
nimfx = nimfx
```

`input-method-v1` 플러그인이 있어야 Wayfire가 입력을 Nimfx에 전달합니다. 이 플러그인은 기본으로 꺼져 있습니다. Wayfire의 `enable_input_method_v2` 옵션은 시험해 보니 동작하지 않았습니다.

이 컴포지터들은 입력을 Nimfx에 직접 전달하므로 Wayland 프로그램 대부분은 환경 변수 없이도 동작합니다. X11 프로그램과 Qt 5 프로그램에는 변수가 필요합니다. 확인하는 방법은 [3단계](#3-다시-로그인해서-확인)에 있습니다.

### 트레이 아이콘

트레이 아이콘은 지금 선택된 언어를 보여 줍니다. StatusNotifierItem을 지원하는 패널에만 나타납니다. i3bar나 tint2처럼 지원하지 않는 패널에서도 입력은 되며, 설정은 `nimfx-settings`로 엽니다.

GNOME에는 AppIndicator 확장이 필요합니다. Ubuntu에는 이미 들어 있습니다. Debian, Fedora, Arch에서는 `gnome-shell-extension-appindicator`를 설치합니다. 다시 로그인한 뒤 GNOME 확장 앱에서 확장 기능을 켭니다. openSUSE Leap에는 이 패키지가 없습니다.

## 3. 다시 로그인해서 확인

로그아웃했다가 다시 로그인합니다. 그다음 터미널을 열어 변수를 확인합니다.

```bash
env | grep -E 'IM_MODULE|XMODIFIERS'
```

`GTK_IM_MODULE`과 `QT_IM_MODULE`은 `nimfx`여야 합니다. `XMODIFIERS`는 `@im=nimfx`여야 합니다. 이 세 값 중 하나에 `fcitx`나 `ibus`가 있으면 예전 설정이 아직 적용되고 있는 것입니다. [예전 설정 찾기](#예전-설정-찾기)에서 찾는 방법을 설명합니다.

다음 두 가지는 정상입니다. GNOME은 `QT_IM_MODULES=wayland;ibus`를 직접 설정합니다. 이름이 복수인 `QT_IM_MODULES`이지, `QT_IM_MODULE`이 아닙니다. 예전 설정이 아닙니다. sway, labwc와 비슷한 Wayland 세션에서는 변수가 비어 있을 수 있습니다. Wayland 프로그램 대부분은 변수 없이도 동작합니다.

X11 프로그램과 Qt 5 프로그램에는 변수가 필요합니다. 비어 있다면 `~/.profile`에서 변수를 불러옵니다.

```bash
cat >> ~/.profile <<'END'
export $(/usr/lib/systemd/user-environment-generators/30-systemd-environment-d-generator)
END
```

bash를 쓰고 `~/.bash_profile`이 있다면 `~/.profile` 대신 그 파일에 추가합니다. 그 파일이 있으면 bash가 `~/.profile`을 읽지 않습니다.

아래 표의 키를 눌러도 아무 일도 일어나지 않으면 변수를 다시 확인합니다. 그다음 [예전 설정 찾기](#예전-설정-찾기)를 봅니다.

이제 텍스트 편집기를 열고 다음 키를 눌러 봅니다.

| 키 | 동작 |
|---|---|
| `한/영` | 영어와 한국어를 오갑니다 |
| `Ctrl+Space`, `Shift+Space` | 다음 언어로 넘어갑니다 |
| `Ctrl+Alt+J` | 영어와 일본어를 오갑니다 |
| `Ctrl+Alt+R` | 영어와 중국어를 오갑니다 |

이 키들과 사용할 언어, 한글 자판은 `nimfx-settings`에서 바꿉니다.

### 영어와 한국어만 오가기

`Ctrl+Space`와 `Shift+Space`는 모든 언어를 차례로 돌립니다. 일본어를 쓰면 두 번 누른 뒤 영어로 돌아가지 않고 일본어가 나옵니다. 영어와 한국어만 쓴다면 그 키를 한국어 단축키로 지정합니다. 다음은 `Shift+Space`의 예입니다.

```bash
gsettings set org.nimfx.engines.nimfx-libhangul shortcuts-to-lang "['Hangul', '<Shift> space']"
gsettings set org.nimfx.engines.nimfx-libhangul shortcuts-to-sys "['Hangul', '<Shift> space']"
```

첫 번째 명령은 그 키를 한국어에 추가합니다. 두 번째 명령은 같은 키를 시스템 언어에 추가합니다. 키를 누르면 두 언어 사이를 오갑니다.

`Ctrl+Space`로 하려면 `<Control> space`라고 적습니다.

### 비밀번호 입력란

비밀번호 입력란에서는 시스템 키보드로 입력되고, 트레이 아이콘도 시스템 키보드로 바뀝니다. 이때 언어 전환 키는 동작하지 않습니다. 입력란을 벗어나면 쓰던 언어로 돌아옵니다.

GNOME 터미널, Ptyxis처럼 VTE 라이브러리를 쓰는 터미널에서는 `sudo`, `su`, `ssh`가 비밀번호를 물을 때도 똑같이 동작합니다. 이때 `GTK_IM_MODULE`이 `nimfx`여야 합니다. 트레이 아이콘은 비밀번호의 첫 글자를 누를 때 바뀝니다.

다음 경우에는 비밀번호를 입력하는 중인지 Nimfx가 알 수 없습니다. 직접 영어로 바꿔야 합니다.

- Konsole, kitty, foot, Alacritty 같은 다른 터미널
- tmux 안이나 `ssh`로 접속한 다른 컴퓨터에서 묻는 비밀번호
- `sudo passwd`처럼 `sudo`로 실행한 프로그램이 묻는 비밀번호 (`sudo` 자신의 비밀번호는 괜찮습니다)
- XIM을 쓰는 프로그램

## Fcitx5에서 옮기기

이 순서로 합니다.

1. 설정을 저장합니다.
2. 이 문서의 1단계와 2단계를 합니다.
3. Fcitx5를 제거합니다.
4. [예전 설정 찾기](#예전-설정-찾기)를 따라 하고, 3단계처럼 다시 로그인합니다.

Nimfx에는 한국어, 일본어(Mozc), 중국어(Rime) 엔진이 있습니다. Unikey나 Chewing처럼 다른 Fcitx5 엔진을 쓴다면 Nimfx로 대신할 수 없습니다.

### 설정 저장

Nimfx는 Fcitx5의 설정을 읽지 않습니다. 두벌식이 아닌 한글 자판을 쓴다면 이름을 확인해 둡니다.

```bash
grep Keyboard ~/.config/fcitx5/conf/hangul.conf
```

Mozc 사전은 어떤 입력기에서나 `~/.config/mozc`에 저장되므로 복사할 필요가 없습니다. Rime를 쓴다면 Fcitx5를 끄고 파일을 복사합니다. Fcitx5를 제거하기 전에 합니다.

```bash
fcitx5-remote -e
mkdir -p ~/.config/nimfx
cp -r ~/.local/share/fcitx5/rime ~/.config/nimfx/
```

### Nimfx 설치 후 Fcitx5 제거

먼저 이 문서의 1단계와 2단계를 따라 합니다. 그다음 Fcitx5를 제거합니다.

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

Fedora에서는 이 단계를 건너뛰지 마세요. `fcitx5-autostart` 패키지가 로그인할 때마다 모든 사용자의 변수를 `fcitx`로 설정합니다.

Arch에서는 `emacs-mozc`를 설치하기 전에 `fcitx5-mozc`를 제거합니다. 둘 다 Mozc를 포함하고 있어 함께 설치할 수 없습니다.

끝으로 [예전 설정 찾기](#예전-설정-찾기)를 따라 하고, 3단계처럼 다시 로그인합니다.

### 달라지는 점

- Fcitx5에서 `Ctrl+Space`는 입력기를 켜고 끕니다. Nimfx에서는 다음 언어로 넘어갑니다. 바꾸려면 [영어와 한국어만 오가기](#영어와-한국어만-오가기)를 참고하세요.
- 한글 자판은 `nimfx-settings`에서 고릅니다. 두 프로그램 모두 libhangul의 자판을 쓰므로 이름이 같습니다.

## IBus에서 옮기기

이 순서로 합니다.

1. 이 문서의 1단계와 2단계를 합니다.
2. 설정을 복사합니다. IBus 엔진을 지우기 전에 합니다.
3. IBus 엔진을 제거합니다.
4. [예전 설정 찾기](#예전-설정-찾기)를 따라 하고, 3단계처럼 다시 로그인합니다.

Nimfx에는 한국어, 일본어(Mozc), 중국어(Rime) 엔진이 있습니다. `ibus-table`이나 `ibus-unikey`처럼 다른 IBus 엔진을 쓴다면 Nimfx로 대신할 수 없습니다.

### Nimfx 설치와 설정 복사

먼저 이 문서의 1단계와 2단계를 따라 합니다. IBus 엔진은 아직 지우지 마세요. 다음 명령이 `ibus-hangul`의 설정을 읽어 한글 자판을 복사합니다.

```bash
gsettings set org.nimfx.engines.nimfx-libhangul get-method-infos \
    "$(gsettings get org.freedesktop.ibus.engine.hangul hangul-keyboard)"
```

이 명령은 `ibus-hangul`에서 자판을 읽어 Nimfx 한글 엔진에 같은 값을 씁니다.

Mozc 사전은 어떤 입력기에서나 `~/.config/mozc`에 저장되므로 복사할 필요가 없습니다. Rime를 쓴다면 파일을 복사합니다.

```bash
mkdir -p ~/.config/nimfx
cp -r ~/.config/ibus/rime ~/.config/nimfx/
```

### IBus 엔진 제거

더는 쓰지 않는 엔진을 제거합니다. 다음은 `ibus-hangul`의 예입니다.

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

이 명령들은 `ibus` 패키지를 남겨 둡니다. GNOME에서는 `ibus`를 지우지 마세요. 이유는 [GNOME Wayland](#gnome-wayland)에 있습니다. 다른 데스크톱에서는 `ibus`가 필요한 패키지가 없다면 함께 지워도 됩니다.

끝으로 [예전 설정 찾기](#예전-설정-찾기)를 따라 하고, 3단계처럼 다시 로그인합니다.

### 달라지는 점

- `ibus-hangul`에서 `Shift+Space`는 영어와 한국어를 오갑니다. Nimfx에서는 다음 언어로 넘어갑니다. 바꾸려면 [영어와 한국어만 오가기](#영어와-한국어만-오가기)를 참고하세요.
- GNOME에서는 입력 소스가 Nimfx 하나뿐이므로 `Super+Space`로 언어를 바꿀 수 없습니다. Nimfx 단축키나 트레이 아이콘을 씁니다.

## Nimf에서 옮기기

이 순서로 합니다.

1. Nimfx를 설치합니다. 아래 표는 기존 Nimf의 처리 방식을 보여 줍니다.
2. 설정과 Rime 파일을 복사합니다.
3. Nimf를 잘 쓰고 있었더라도 2단계를 다시 합니다.
4. 3단계처럼 다시 로그인합니다.

Nimf와 Nimfx는 함께 설치할 수 없습니다. 이미 설치된 Nimf는 Nimfx를 설치하는 방법에 따라 다음과 같이 처리됩니다.

| 설치 방법 | 기존 Nimf |
|---|---|
| `apt` | 제거합니다. 설정 파일은 `sudo apt purge nimf`를 실행할 때까지 `/etc`에 남습니다. |
| `dnf`, `zypper` | 제거합니다. |
| `pacman`, `makepkg -si` | `pacman`이 제거할지 묻습니다. `y`로 답하세요. 다르게 답하면 아무것도 설치하지 않습니다. |
| `make install` | 오류를 내고 멈춥니다. Nimf를 먼저 제거하세요. |

Nimfx는 Nimf의 설정을 읽지 않습니다. 1단계를 마친 뒤 쓰던 설정과 Rime 파일을 복사합니다. 첫 번째 명령은 dconf 설정을 `/org/nimf/`에서 `/org/nimfx/`로 복사하고 이름을 바꿉니다. 두 번째 명령은 `~/.config/nimf`가 있을 때만 Rime 파일을 복사합니다.

```bash
dconf dump /org/nimf/ | sed 's/nimf/nimfx/g' | dconf load /org/nimfx/
mkdir -p ~/.config/nimfx
test ! -d ~/.config/nimf || cp -r ~/.config/nimf/. ~/.config/nimfx/
```

명령과 입력 모듈의 이름도 바뀌었습니다. Nimf를 잘 쓰고 있었더라도 2단계를 다시 합니다. Nimf의 설정에서 **환경 변수 설정**을 켰다면 `nimfx-settings`에서도 켭니다. 그러면 예전 설정이 새 설정으로 바뀝니다.

하모니카의 `install` 스크립트는 기본으로 `ibus-daemon`을 끕니다. 그 스크립트를 실행했다면 `/usr/bin/ibus-daemon.bak`을 `/usr/bin/ibus-daemon`으로 되돌립니다. GNOME에는 `ibus-daemon`이 필요합니다.

## 예전 설정 찾기

패키지를 지운 뒤에도 내 설정 파일에 남은 줄이 Fcitx5, IBus, Nimf를 계속 선택할 수 있습니다. 아래 명령을 실행하면 그런 줄이 나옵니다.

```bash
grep -rnE 'fcitx|ibus|nimf([^x]|$)' /etc/environment ~/.profile ~/.bash_profile \
    ~/.bashrc ~/.zprofile ~/.zshrc ~/.xprofile ~/.xim ~/.xinitrc ~/.xinputrc \
    ~/.pam_environment ~/.config/environment.d ~/.config/autostart 2>/dev/null
```

`nimf([^x]|$)`는 `nimf` 뒤에 `x`가 아닌 문자가 오거나 단어의 끝에 오는 경우를 찾습니다. `nimfx` 자체는 찾지 않습니다.

`GTK_IM_MODULE`, `QT_IM_MODULE`, `XMODIFIERS`, `INPUT_METHOD`를 설정하는 줄을 지웁니다. 예전 입력기를 시작하는 줄도 지웁니다. `/etc/environment`를 고치려면 `sudo`가 필요합니다. `~/.config/autostart`에 있는 파일이 나오면 그 파일을 지웁니다.

Ubuntu와 Debian의 `im-config`는 직접 작성한 `~/.xinputrc`를 바꾸지 않고, 파일이 "manually managed"라고 알려 줍니다. 이 파일을 지우고 `im-config -n nimfx`를 다시 실행합니다.

`~/.config/environment.d`의 파일은 이름순으로 읽습니다. 마지막 파일의 값이 적용됩니다. 그래서 `fcitx5.conf` 같은 파일이 있으면 Nimfx의 `50-input.conf`보다 우선합니다.

## 테스트하지 않은 것

- Snap과 Flatpak 프로그램. 시스템에 설치된 Nimfx 입력 모듈을 볼 수 없습니다.
- Cinnamon, labwc, Hyprland, Wayfire 설정 단계. 회귀 테스트가 다루지 않습니다. 2026년 12월에 Arch Linux에서 직접 해 봤을 때는 동작했습니다.
- arm64 패키지. 위 표에는 arm64 대상이 있지만, [회귀 테스트](tests/regression/README.md)는 x86_64만 다룹니다.
