# Nimfx

[![Build](https://github.com/KMilhan/nimfx/actions/workflows/build.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimfx/actions/workflows/build.yml)
[![Memory safety](https://github.com/KMilhan/nimfx/actions/workflows/memory.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimfx/actions/workflows/memory.yml)
[![Distribution regression](https://github.com/KMilhan/nimfx/actions/workflows/regression.yml/badge.svg?branch=master)](https://github.com/KMilhan/nimfx/actions/workflows/regression.yml)
![version](https://img.shields.io/badge/version-1.4.19-blue)

[English](README.md) | **한국어**

Nimfx는 리눅스에서 한국어, 일본어, 중국어를 입력하는 입력기 프레임워크입니다.

이 프로젝트는 [하모니카팀](https://hamonikr.org)의 작업을 바탕으로 합니다. 하모니카팀은 김호동 님이 만든 원래 Nimf를 이어받아 개발해 왔습니다. 이 프로젝트는 [hamonikr/nimf](https://github.com/hamonikr/nimf) 1.4.19에서 출발해 다른 이름으로 따로 개발하며, 아래 변경사항은 하모니카 릴리스에 들어 있지 않습니다.

![Nimfx 설정](docs/nimfx-ko.png)

## 하모니카 1.4.19 이후 변경사항

- 설정 창, 후보 창, 조합 중인 글자를 보여 주는 창이 GTK4를 사용합니다.
- Wayland 서비스가 `zwp_input_method_v2`를 지원하고, 없으면 `zwp_input_method_v1`을 사용합니다.
- Wayland 모드의 JetBrains IDE처럼 GNOME을 통해서만 입력을 받는 앱을 위해 IBus 엔진을 추가했습니다.
- 일본어 엔진을 Anthy에서 Mozc로 바꿨습니다.
- 트레이 아이콘이 D-Bus의 StatusNotifierItem을 직접 사용하므로 `libayatana-appindicator`가 필요 없습니다.
- GTK2와 Qt5 입력 모듈을 제거했습니다.

## 지원 범위

| 언어 | 엔진 | 참고 |
|---|---|---|
| 한국어 | `libhangul` | 두벌식, 세벌식, 사용자 자판 |
| 일본어 | Mozc | `Ctrl+Alt+J`로 전환합니다. `mozc_emacs_helper`가 필요합니다. deb와 rpm 패키지는 함께 설치합니다. Arch에서는 AUR의 `emacs-mozc`를 설치하세요. |
| 중국어 | `librime` | 번체, 간체 |

X11과 Wayland에서 동작합니다. GTK3, GTK4, Qt6용 입력 모듈과 IBus 엔진이 있고, 그 밖의 X11 프로그램은 XIM 서버로 지원합니다.

예전 m17n 엔진은 기본 빌드에서 빠져 있으며 테스트하지 않습니다.

## 설치

이 저장소에는 아직 바이너리 릴리스가 없으므로 직접 빌드해야 합니다. `install` 스크립트는 릴리스를 내려받으므로 첫 릴리스가 나오기 전에는 동작하지 않습니다. 하모니카 릴리스 페이지의 패키지는 위 변경사항이 없는 하모니카의 Nimf입니다.

Nimf와 Nimfx는 함께 설치할 수 없습니다. 지금 Nimf를 쓰고 있다면 [Nimf에서 옮기기](#nimf에서-옮기기)를 먼저 읽어 주세요.

### 패키지 빌드

빌드 스크립트를 쓰려면 Podman이 필요합니다. 컨테이너 안에서 빌드하고 패키지를 `dist/<대상>/`에 저장합니다.

```bash
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh ubuntu.2404
```

| 배포판 | x86_64 대상 | arm64 대상 |
|---|---|---|
| Ubuntu 22.04 | `ubuntu.2204` | |
| Ubuntu 24.04 | `ubuntu.2404` | `ubuntu.2404.arm64` |
| Ubuntu 26.04 | `ubuntu.2604` | `ubuntu.2604.arm64` |
| Debian 12 | `debian.bookworm` | `debian.bookworm.arm64` |
| Debian 13 | `debian.trixie` | `debian.trixie.arm64` |
| Fedora (최신) | `fedora.latest` | `fedora.latest.arm64` |
| openSUSE Leap 16.1 | `opensuse` | `opensuse.arm64` |

[회귀 테스트](tests/regression/README.md)는 x86_64만 다룹니다. x86_64 컴퓨터에서 arm64 대상을 빌드하려면 먼저 `./scripts/setup-multiarch.sh`를 한 번 실행합니다.

배포판에 맞는 패키지를 설치합니다.

```bash
# Ubuntu, Debian
sudo apt install ./dist/ubuntu.2404/nimfx_*.deb

# Fedora
sudo dnf install ./dist/fedora.latest/nimfx-[0-9]*.x86_64.rpm

# openSUSE
sudo zypper install ./dist/opensuse/nimfx-[0-9]*.x86_64.rpm
```

Arch Linux에서는 아래 방법으로 소스에서 빌드합니다. `arch` 대상과 `PKGBUILD`는 이 저장소의 릴리스 태그를 내려받는데, 아직 태그가 없습니다.

### 소스에서 빌드

[BUILD.md](BUILD.md)에서 배포판에 맞는 의존성을 설치한 뒤 실행합니다.

```bash
git clone https://github.com/KMilhan/nimfx
cd nimfx
NOCONFIGURE=1 ./autogen.sh
./configure --prefix=/usr/local
make -j "$(nproc)"
sudo make install
```

`./configure --help`에서 전체 옵션을 볼 수 있습니다. 예를 들어 `--disable-x11`은 Wayland 전용으로 빌드합니다.

### Nimf에서 옮기기

이미 설치된 Nimf는 Nimfx를 설치하는 방법에 따라 다음과 같이 처리됩니다.

| 설치 방법 | 기존 Nimf |
|---|---|
| `apt` | 제거합니다. 설정 파일은 `sudo apt purge nimf`를 실행할 때까지 `/etc`에 남습니다. |
| `dnf`, `zypper` | 제거합니다. |
| `pacman` | 제거할지 묻습니다. `y`로 답하세요. 다르게 답하면 아무것도 설치하지 않습니다. |
| `make install` | 오류를 내고 멈춥니다. Nimf를 먼저 제거하세요. |

Nimfx는 Nimf의 설정을 읽지 않습니다. 쓰던 설정과 Rime 파일을 그대로 쓰려면 다음과 같이 복사합니다.

```bash
dconf dump /org/nimf/ | sed 's/nimf/nimfx/g' | dconf load /org/nimfx/
test ! -d ~/.config/nimf || cp -r ~/.config/nimf ~/.config/nimfx
```

명령과 입력 모듈의 이름도 바뀌었습니다. `GTK_IM_MODULE`, `QT_IM_MODULE`, `XMODIFIERS`를 설정한 곳과 GNOME 입력 소스에서 `nimf`를 `nimfx`로 바꿉니다. 새 값은 [설정](#설정) 절에 있습니다. `nimf-settings`에서 "환경 변수 설정"을 켜 두었다면 `nimfx-settings`에서 껐다가 다시 켭니다.

## 설정

Debian과 Ubuntu에서는 `im-config -n nimfx`를 실행합니다. 로그인하면 패키지가 Nimfx를 자동으로 시작합니다.

다른 배포판을 쓰거나 소스에서 빌드했다면 로그인할 때 Nimfx가 시작되도록 직접 등록합니다. 저장소 디렉터리에서 실행합니다.

```bash
mkdir -p ~/.config/autostart
cp debian/nimfx-autostart.desktop ~/.config/autostart/
```

그리고 `~/.xprofile`에 다음 변수를 설정합니다. Wayland 세션에서는 `~/.config/environment.d/nimfx.conf`에 `export` 없이 적습니다.

```bash
export GTK_IM_MODULE=nimfx
export QT_IM_MODULE=nimfx
export XMODIFIERS="@im=nimfx"
```

로그아웃했다가 다시 로그인합니다. `Ctrl+Space`, `Shift+Space`, `한/영` 키로 엔진을 전환합니다. 단축키, 엔진, 자판은 `nimfx-settings`에서 바꿉니다.

### GNOME Wayland

일부 Wayland 앱은 입력을 GNOME에만 보내고, GNOME은 이를 IBus로 넘깁니다. Wayland 모드의 JetBrains IDE, Chromium, Electron 앱이 그렇습니다. 이 앱들은 `GTK_IM_MODULE`과 `QT_IM_MODULE`을 쓰지 않으므로 Nimfx는 IBus 엔진으로 입력을 전달합니다. 이 엔진은 `ibus-1.0`이 있을 때 빌드됩니다.

입력 소스를 Nimfx 하나로 지정합니다.

```bash
gsettings set org.gnome.desktop.input-sources sources "[('ibus', 'nimfx')]"
```

**설정 → 키보드 → 입력 소스 → 기타 → Nimfx**에서 추가해도 됩니다.

이 앱들은 `ibus-daemon`이 있어야 입력할 수 있으므로 IBus를 지우거나 끄지 마세요. 하모니카의 `install` 스크립트는 기본으로 `ibus-daemon`을 끕니다. 그 스크립트를 실행했다면 `/usr/bin/ibus-daemon.bak`을 `/usr/bin/ibus-daemon`으로 되돌립니다.

언어는 Nimfx 단축키나 트레이 아이콘으로 전환합니다. 다른 GNOME 입력 소스를 함께 추가하면, 그 소스가 선택된 동안에는 키가 Nimfx에 전달되지 않습니다.

### 트레이 아이콘

트레이 아이콘은 StatusNotifierItem을 지원하는 패널에만 나타납니다. i3bar나 tint2처럼 지원하지 않는 패널에서도 입력은 되며, 설정은 `nimfx-settings`로 엽니다.

GNOME에는 AppIndicator 확장이 필요합니다. Fedora, Debian, Ubuntu, Arch Linux의 패키지 이름은 `gnome-shell-extension-appindicator`입니다. 설치하고 다시 로그인한 뒤 GNOME 확장 앱에서 켭니다.

## 한글 자판 배열 추가

libhangul에서 사용하는 한글 자판 배열은 다음 경로에 XML 파일로 정의됩니다:

- **시스템 전체**: `/usr/share/libhangul/keyboards`
- **사용자별**: `$HOME/.local/share/libhangul/keyboards` 또는 `$XDG_DATA_HOME/libhangul/keyboards`

기본 제공 예제를 참고하세요:
- `docs/hangul-keyboard-2.xml`
- `docs/hangul-combination-default.xml`

### 일반적인 구조

```xml
<?xml version="1.0" encoding="UTF-8"?>
<hangul-keyboard id="2" type="jamo">
  <name>Dubeolsik</name>
  <name xml:lang="ko">두벌식</name>

  <map id="0">
    <item key="0x41" value="0x1106"/>
    <item key="0x42" value="0x1172"/>
    ...
  </map>

  <combination id="0">
    <item first="0x1100" second="0x1100" result="0x1101"/>
    <item first="0x1169" second="0x1161" result="0x116a"/>
    ...
  </combination>
  <!-- 또는 -->
  <include file="hangul-combination-default.xml"/>
</hangul-keyboard>
```

### 요소 설명

- **`hangul-keyboard`**: 루트 요소
  - `id`: 입력기에서 사용하는 식별자
  - `type`: `jamo`, `jamo-yet`, `jaso`, `jaso-yet`, `ro`
- **`name`**: 표시 이름, `xml:lang`로 지역화 가능
- **`map`**: 키-유니코드 매핑(항상 id=0)
- **`combination`**: 연속 조합 규칙(항상 id=0)
- **`include`**: 다른 XML을 경로로 인라인 포함

## 문서

- [BUILD.md](BUILD.md): 의존성, 빌드 옵션, 디버깅 (영어)
- [DOCKER-BUILD.md](DOCKER-BUILD.md): Podman으로 패키지 빌드
- [BENCHMARK.md](BENCHMARK.md): 하모니카 Nimf 및 다른 입력기와 비교한 입력 지연 시간 (영어)
- [docs/memory-safety.md](docs/memory-safety.md): 메모리 소유권 규칙과 sanitizer 검사 (영어)
- [tests/regression](tests/regression/README.md): sway와 KWin에서 하는 패키지 테스트 (영어)

## 기여

이 저장소의 `master` 브랜치로 Pull Request를 보내 주세요. 하모니카 릴리스에서도 같은 문제가 생기면 [hamonikr/nimf](https://github.com/hamonikr/nimf/issues)에도 알려 주세요.

## 만든 사람들과 라이선스

[하모니카팀](https://hamonikr.org)의 작업과 김호동 님의 원래 [Nimf](https://gitlab.com/nimf-i18n/nimf)를 바탕으로 합니다. 하모니카팀은 [Liberapay](https://liberapay.com/hamonikr/)에서 후원할 수 있습니다.

Nimfx는 GNU Lesser General Public License 버전 3 또는 그 이후 버전을 따릅니다. 전문은 [COPYING](COPYING)에 있습니다.
