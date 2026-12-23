#!/bin/bash

# ARM64 빌드를 위한 로컬 환경 설정 스크립트
set -euo pipefail

# 배포판에 따라 이름 뒤에 -static 등이 붙음
is_registered() { compgen -G '/proc/sys/fs/binfmt_misc/qemu-aarch64*' > /dev/null; }

if [ "$(uname -m)" = "aarch64" ]; then
    echo "✅ ARM64 시스템이므로 설정이 필요 없습니다."
elif is_registered; then
    echo "✅ ARM64용 QEMU가 이미 등록되어 있습니다."
else
    # 커널에 등록하는 작업이라 이 단계만 root 권한이 필요합니다.
    echo "⚙️ ARM64용 QEMU 등록 중..."
    sudo podman run --rm --privileged docker.io/tonistiigi/binfmt --install arm64
    if ! is_registered; then
        echo "Error: QEMU 등록에 실패했습니다." >&2
        exit 1
    fi
fi

echo "🎉 ARM64 빌드 환경 설정 완료!"
echo ""
echo "이제 다음 명령으로 ARM64 빌드를 테스트할 수 있습니다:"
echo "  ./scripts/build-docker-multiarch.sh ubuntu.2404.arm64"
