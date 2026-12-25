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
- 비밀번호 입력란에서는 시스템 키보드로 입력되고, 벗어나면 쓰던 언어로 돌아옵니다. GNOME 터미널, Ptyxis처럼 VTE를 쓰는 터미널에서 `sudo`, `su`, `ssh`가 비밀번호를 물을 때도 똑같이 동작합니다. 동작하지 않는 경우는 [INSTALL-ko.md](INSTALL-ko.md#비밀번호-입력란)에 있습니다.
- GTK2 입력 모듈을 제거했습니다.

## 지원 범위

| 언어 | 엔진 | 참고 |
|---|---|---|
| 한국어 | `libhangul` | 두벌식, 세벌식, 사용자 자판 |
| 일본어 | Mozc | `Ctrl+Alt+J`로 전환합니다. `mozc_emacs_helper`가 필요합니다. deb와 rpm 패키지는 함께 설치합니다. Arch에서는 AUR의 `emacs-mozc`를 설치하세요. |
| 중국어 | `librime` | 번체, 간체 |

X11과 Wayland에서 동작합니다. GTK3, GTK4, Qt5, Qt6용 입력 모듈과 IBus 엔진이 있고, 그 밖의 X11 프로그램은 XIM 서버로 지원합니다.

예전 m17n 엔진은 기본 빌드에서 빠져 있으며 테스트하지 않습니다.

## 설치

아직 내려받을 수 있는 릴리스가 없으므로 패키지를 직접 빌드합니다. Ubuntu 24.04에서는 다음과 같이 합니다.

```bash
sudo apt install git podman
git clone https://github.com/KMilhan/nimfx
cd nimfx
./scripts/build-docker.sh ubuntu.2404
sudo apt install ./dist/ubuntu.2404/nimfx_*.deb
im-config -n nimfx
```

로그아웃했다가 다시 로그인하면 `한/영` 키로 영어와 한국어를 오갈 수 있습니다. 단축키, 언어, 자판은 `nimfx-settings`에서 바꿉니다.

배포판과 데스크톱별 방법은 [INSTALL-ko.md](INSTALL-ko.md)에 있습니다.

- 패키지 설치: [Ubuntu, Debian](INSTALL-ko.md#ubuntu-debian), [Fedora](INSTALL-ko.md#fedora), [openSUSE](INSTALL-ko.md#opensuse-leap-161), [Arch Linux](INSTALL-ko.md#arch-linux), [그 밖의 배포판](INSTALL-ko.md#그-밖의-배포판)
- 데스크톱 설정: [GNOME](INSTALL-ko.md#gnome-wayland), [KDE](INSTALL-ko.md#kde-plasma-wayland), [Cinnamon](INSTALL-ko.md#cinnamon-wayland), [sway, labwc, Hyprland, Wayfire](INSTALL-ko.md#sway-labwc-hyprland-wayfire)
- 다른 입력기에서 옮기기: [Fcitx5](INSTALL-ko.md#fcitx5에서-옮기기), [IBus](INSTALL-ko.md#ibus에서-옮기기), [Nimf](INSTALL-ko.md#nimf에서-옮기기)

`install` 스크립트는 릴리스를 내려받으므로 첫 릴리스가 나오기 전에는 동작하지 않습니다. 하모니카 릴리스 페이지의 패키지는 위 변경사항이 없는 하모니카의 Nimf입니다.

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

- [INSTALL-ko.md](INSTALL-ko.md): 설치, 설정, 다른 입력기에서 옮기기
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
