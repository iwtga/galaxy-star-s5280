#!/usr/bin/env bash
# Build linux.img: the kernel plus a small BusyBox system that runs from RAM.
# Usage: ./build.sh <work dir>    (the same directory that kernel/build.sh filled; needs docker and curl)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); W=$(cd "$1" && pwd); V=busybox-1.38.0
SHA=34f9ea6ff8636f2c9241153b9114eefa9e65674a45318ae1ef95bb5f31c53bb2
IMAGE=$W/out/arch/arm/boot/Image; [ -f "$IMAGE" ] || { echo "run kernel/build.sh $1 first"; exit 1; }
[ -f "$W/$V.tar.bz2" ] || curl -fsS -m 120 -o "$W/$V.tar.bz2" "https://busybox.net/downloads/$V.tar.bz2"
echo "$SHA  $W/$V.tar.bz2" | sha256sum -c --quiet
N=libnl-3.2.25; P=wpa_supplicant-2.11
[ -f "$W/$N.tar.gz" ] || curl -fsSL -m 120 -o "$W/$N.tar.gz" "https://github.com/thom311/libnl/releases/download/libnl3_2_25/$N.tar.gz"
[ -f "$W/$P.tar.gz" ] || curl -fsSL -m 120 -o "$W/$P.tar.gz" "https://w1.fi/releases/$P.tar.gz"
sha256sum -c --quiet <<S
8beb7590674957b931de6b7f81c530b85dc7c1ad8fbda015398bc1e8d1ce8ec5  $W/$N.tar.gz
912ea06f74e30a8e36fbb68064d6cdff218d8d591db0fc5d75dee6c81ac7fc0a  $W/$P.tar.gz
S
for f in "$N" "$P"; do [ -d "$W/$f" ] || tar xzf "$W/$f.tar.gz" -C "$W"; done
[ -d "$W/$V" ] || tar xjf "$W/$V.tar.bz2" -C "$W"
mkdir -p "$W/bb"
docker run --rm --network none --user "$(id -u):$(id -g)" -v "$W/$V:/src:ro" -v "$W/bb:/bb" s5280-kbuild bash -ec '
  export ARCH=arm CROSS_COMPILE=arm-linux-gnueabi-; cd /src; make -s O=/bb defconfig > /dev/null; cd /bb
  # Off: features this old toolchain or kernel cannot build, and network login servers.
  sed -i -E "s/^# CONFIG_STATIC is not set/CONFIG_STATIC=y/
    s/^CONFIG_(TC|FEATURE_TC_INGRESS|USE_BB_CRYPT_YES|SHA1_HWACCEL|SHA256_HWACCEL|FEATURE_MOUNT_NFS|FEATURE_INETD_RPC|LINUXRC|TELNETD|FTPD|TFTPD)=y/# CONFIG_\1 is not set/
    s/^CONFIG_EXTRA_CFLAGS=.*/CONFIG_EXTRA_CFLAGS=\"-march=armv7-a -mthumb\"/" .config
  yes "" | make -s oldconfig > /dev/null
  make -j"$(nproc)" > build.log 2>&1 || { grep -E "rror|undefined" build.log; exit 1; }'
docker run --rm --network none --user "$(id -u):$(id -g)" -v "$W:/w" -v "$HERE/wifi-tools.sh:/b.sh:ro" s5280-kbuild bash /b.sh
rm -rf "$W/root"; cp -a "$HERE/rootfs" "$W/root"; cp "$W/bb/busybox" "$W/root/bin/busybox"
cp "$W"/wifi-bin/* "$W/root/bin/"; mkdir -p "$W/root/lib"
docker run --rm --network none --user "$(id -u):$(id -g)" -v "$W:/w" s5280-kbuild arm-linux-gnueabi-strip --strip-debug \
  -o /w/root/lib/dhd.ko /w/out/drivers/net/wireless/bcmdhd/dhd.ko
python3 -I "$HERE/../testkit/mkimg.py" "$IMAGE" "$W/root" "$W/linux.img"
