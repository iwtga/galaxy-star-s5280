#!/usr/bin/env bash
# Build the GT-S5280 test kernel. Usage: ./build.sh <empty work dir>   (needs git and docker)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); W=$(mkdir -p "$1" && cd "$1" && pwd)
COMMIT=7ff84174; REPO=https://github.com/mint2g/kernel_legacy_stock.git
[ -d "$W/src/.git" ] || { git clone -q --depth 1 -b stock-uni "$REPO" "$W/src"; git -C "$W/src" apply "$HERE/stock-uni.patch"; }
case $(git -C "$W/src" rev-parse HEAD) in $COMMIT*) ;; *) echo "note: upstream moved since this was tested ($COMMIT)";; esac
docker build -q -t s5280-kbuild - < "$HERE/Dockerfile" > /dev/null
mkdir -p "$W/out"
docker run --rm --network none --user "$(id -u):$(id -g)" -v "$W/src:/src:ro" -v "$W/out:/out" \
  -v "$HERE/../data/kernel.config:/phone.config:ro" -v "$HERE/../testkit/init.c:/init.c:ro" s5280-kbuild bash -ec '
  export ARCH=arm CROSS_COMPILE=arm-linux-gnueabi- KBUILD_BUILD_USER=test KBUILD_BUILD_HOST=s5280; cd /src
  grep -vE "CONFIG_(DEVTMPFS|DEVTMPFS_MOUNT|FRAMEBUFFER_CONSOLE|FONTS|FONT_8x8|LOCALVERSION|LOCALVERSION_AUTO)[ =]" /phone.config > /out/.config
  printf "%s\n" CONFIG_DEVTMPFS=y CONFIG_DEVTMPFS_MOUNT=y CONFIG_FRAMEBUFFER_CONSOLE=y CONFIG_FONTS=y CONFIG_FONT_8x8=y \
    "CONFIG_LOCALVERSION=\"-s5280test\"" "# CONFIG_LOCALVERSION_AUTO is not set" >> /out/.config
  yes "" | make -s O=/out oldconfig > /dev/null
  make O=/out -j"$(nproc)" Image > /out/build.log 2>&1 || { grep -E "rror:|\*\*\*" /out/build.log; exit 1; }
  make O=/out -j"$(nproc)" M=drivers/net/wireless/bcmdhd modules > /out/wifi.log 2>&1 || { grep -E "rror" /out/wifi.log; exit 1; }
  arm-linux-gnueabi-gcc -std=gnu99 -march=armv7-a -mthumb -Os -static -w -o /out/test-init /init.c'
python3 -I "$HERE/../testkit/mkimg.py" "$W/out/arch/arm/boot/Image" "$W/out/test-init" "$W/test.img"
