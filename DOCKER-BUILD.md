# Podman 기반 다중 플랫폼 패키지 빌드 가이드

이 문서는 Podman을 사용하여 Nimfx를 다양한 Linux 배포판용 패키지로 빌드하는 방법을 설명합니다.

## 지원 플랫폼

### DEB 패키지 (Debian/Ubuntu)
- Ubuntu 26.04 (Resolute)
- Ubuntu 24.04 (Noble)
- Ubuntu 22.04 (Jammy)
- Debian 12 (Bookworm)
- Debian 13 (Trixie)
- Debian Sid

### RPM 패키지 (Red Hat 계열 / openSUSE)
- Fedora Latest
- openSUSE Leap 16.1

### Arch 패키지
- Arch Linux

## 사전 요구사항

- Podman 설치 (일반 사용자로 실행하며 데몬은 필요 없음)
- Git (소스 코드 관리용)
- 충분한 디스크 공간 (빌드 과정에서 여러 컨테이너 이미지 생성)

## 빌드 방법

### 1. 자동 빌드 스크립트 사용

프로젝트 루트에서 다음 명령을 실행하세요:

```bash
# 특정 플랫폼용 패키지 빌드
./scripts/build-docker.sh debian.bookworm
./scripts/build-docker.sh debian.trixie
./scripts/build-docker.sh ubuntu.2404
./scripts/build-docker.sh ubuntu.2604
./scripts/build-docker.sh fedora.latest
./scripts/build-docker.sh opensuse
./scripts/build-docker.sh arch

# 생성된 패키지 확인
find dist/ -name "*.deb" -o -name "*.rpm" -o -name "*.pkg.tar.*"
```

### 2. 수동 빌드

특정 배포판용 패키지를 수동으로 빌드하려면 먼저 결과를 담을 폴더를 만듭니다.
Podman은 없는 폴더를 마운트하지 않습니다:

```bash
mkdir -p dist
```

#### Ubuntu 24.04 DEB 패키지
```bash
# 이미지 빌드
podman build -f .docker/ubuntu.2404.Dockerfile -t nimfx-builder:ubuntu2404 .

# 패키지 빌드
podman run --rm --security-opt label=disable -v $PWD/dist:/packages --entrypoint="/bin/bash" nimfx-builder:ubuntu2404 -c "
    cd /src
    export DEBIAN_FRONTEND=noninteractive
    debchange --newversion '1.3.8-1' --distribution unstable 'Release version 1.3.8'
    debuild -us -uc -b
    mkdir -p /packages/ubuntu.2404
    cp ../*.deb /packages/ubuntu.2404/
"
```

#### Fedora RPM 패키지
```bash
# 이미지 빌드
podman build -f .docker/fedora.latest.Dockerfile -t nimfx-builder:fedora .

# 패키지 빌드
podman run --rm --security-opt label=disable -v $PWD/dist:/packages --entrypoint="/bin/bash" nimfx-builder:fedora -c "
    cd /src
    dnf install -y rpm-build rpmdevtools
    mkdir -p ~/rpmbuild/{BUILD,RPMS,SOURCES,SPECS,SRPMS}
    VERSION=1.3.8
    tar czf ~/rpmbuild/SOURCES/nimfx-\${VERSION}.tar.gz --transform 's,^,nimfx-\${VERSION}/,' --exclude=dist --exclude=.git *
    cp nimfx.spec ~/rpmbuild/SPECS/
    rpmbuild -ba ~/rpmbuild/SPECS/nimfx.spec
    mkdir -p /packages/fedora.latest
    find ~/rpmbuild/RPMS -name '*.rpm' -exec cp {} /packages/fedora.latest/ \;
"
```

#### Arch Linux 패키지
```bash
# 이미지 빌드
podman build -f .docker/arch.Dockerfile -t nimfx-builder:arch .

# 패키지 빌드
podman run --rm --security-opt label=disable -v $PWD/dist:/packages --entrypoint="/bin/bash" nimfx-builder:arch -c "
    cd /home/builduser/src
    pacman -Sy --noconfirm base-devel
    chown -R builduser:builduser /home/builduser/src
    su builduser -c 'makepkg --noconfirm'
    mkdir -p /packages/arch
    find . -name '*.pkg.tar.*' -exec cp {} /packages/arch/ \;
"
```

#### 🛠️ 로컬 ARM64 빌드 테스트 방법

  1. 멀티 아키텍처 환경 설정

  # 한 번만 실행하면 됩니다
  ./scripts/setup-multiarch.sh

  2. ARM64 빌드 테스트

  # 기존 스크립트 대신 멀티아키텍처 스크립트 사용
  ./scripts/build-docker-multiarch.sh ubuntu.2604.arm64
  ./scripts/build-docker-multiarch.sh ubuntu.2404.arm64
  ./scripts/build-docker-multiarch.sh debian.trixie.arm64


## 빌드 결과

빌드가 완료되면 `dist/` 디렉토리에 다음과 같은 구조로 패키지들이 생성됩니다:

```
dist/
├── debian.bookworm/     # Debian Bookworm DEB 패키지들
│   ├── nimfx_1.3.8-1_amd64.deb
│   └── nimfx-i18n_1.3.8-1_amd64.deb
├── debian.trixie/       # Debian Trixie DEB 패키지들
│   ├── nimfx_1.3.8-1_amd64.deb
│   └── nimfx-i18n_1.3.8-1_amd64.deb
├── ubuntu.2404/         # Ubuntu 24.04 DEB 패키지들
│   ├── nimfx_1.3.8-1_amd64.deb
│   └── nimfx-i18n_1.3.8-1_amd64.deb
├── fedora.latest/       # Fedora RPM 패키지들
│   ├── nimfx-1.3.8-1.fc40.x86_64.rpm
│   └── nimfx-1.3.8-1.fc40.src.rpm
├── opensuse/            # OpenSUSE RPM 패키지들
│   └── nimfx-1.3.8-1.x86_64.rpm
└── arch/                # Arch 패키지들
    └── nimfx-1.3.8-1-any.pkg.tar.zst
```

## 패키지 설치

### Ubuntu/Debian
```bash
sudo apt install ./dist/ubuntu.2404/nimfx_*.deb
# 또는
sudo apt install ./dist/debian.bookworm/nimfx_*.deb
sudo apt-get install -f  # 의존성 해결
```

### Fedora
```bash
sudo dnf install dist/fedora.latest/nimfx-*.rpm
```

### OpenSUSE
```bash
sudo zypper install dist/opensuse/nimfx-*.rpm
```

### Arch Linux
```bash
sudo pacman -U dist/arch/nimfx-*.pkg.tar.zst
```

## 문제 해결

### Podman 권한 문제
일반 사용자로 실행할 때 UID 매핑 오류가 나면 subuid/subgid 범위를 할당합니다:
```bash
sudo usermod --add-subuids 100000-165535 --add-subgids 100000-165535 $USER
podman system migrate
```

### 디스크 공간 부족
빌드 후 불필요한 이미지 정리:
```bash
podman system prune -a
```

### 빌드 실패
특정 배포판에서 빌드가 실패하는 경우, 해당 Dockerfile의 의존성을 확인하세요:
```bash
# 예: Ubuntu 24.04 Dockerfile 확인
cat .docker/ubuntu.2404.Dockerfile
```

### 패키지 경로 오류
생성된 패키지가 예상 위치에 없는 경우:
```bash
# dist 디렉토리 전체 검색
find dist/ -name "*.deb" -o -name "*.rpm" -o -name "*.pkg.tar.*"

# 특정 플랫폼 디렉토리 확인
ls -la dist/ubuntu.2404/
ls -la dist/fedora.latest/
ls -la dist/arch/
```

## 기여하기

새로운 배포판 지원을 추가하려면:

1. `.docker/` 디렉토리에 새 Dockerfile 생성
2. `scripts/build-docker.sh`에서 새 배포판 지원 확인
3. `.github/workflows/release.yml`에 빌드 작업 추가
4. 테스트 후 Pull Request 제출

## 라이선스

이 빌드 시스템은 Nimfx 프로젝트와 동일한 라이선스를 따릅니다.
