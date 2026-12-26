#!/usr/bin/env bash
# Open TWRP on a GT-S5280 without the volume buttons. Android must be running with USB debugging on.
# Usage: ANDROID_SERIAL=<from adb devices> ./enter_twrp.sh recovery.img <sha256 of recovery.img>
# Overwrites the RECOVERY partition. If the image does not boot, you NEED the buttons to recover.
set -u
IMG=${1:?image}; SUM=${2:?sha256}; S=${ANDROID_SERIAL:?set ANDROID_SERIAL}; HERE=$(dirname "$(readlink -f "$0")")
[ "$(sha256sum < "$IMG" | cut -d' ' -f1)" = "$SUM" ] && [ "$(stat -c %s "$IMG")" -le 10485760 ] || { echo "image check failed"; exit 1; }
[ "$(adb -s "$S" shell getprop ro.product.model | tr -d '\r\n')" = GT-S5280 ] || { echo "not a GT-S5280"; exit 1; }
hd() { LD_PRELOAD=$HERE/noreset.so heimdall "$@"; }
dl() { lsusb -d 04e8:685d > /dev/null; }
adb -s "$S" reboot download; for _ in $(seq 60); do dl && break; sleep 1; done; dl || { echo "no Download mode"; exit 1; }
sleep 5
hd print-pit --no-reboot | grep -q 'Partition Name: RECOVERY' || { echo "read check failed, nothing written"; exit 1; }
hd flash --RECOVERY "$IMG" --resume || exit 1
while dl; do sleep 0.3; done
# Android's install-recovery.sh restores the stock recovery during boot, so jump as early as possible.
timeout 180 adb -s "$S" wait-for-usb-device && for _ in 1 2 3 4 5; do adb -s "$S" reboot recovery && break; sleep 0.3; done
