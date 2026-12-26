#!/usr/bin/env bash
# Write a test image to RECOVERY and start it without pressing buttons. READ docs/kernel-tests.md FIRST.
# Usage: ANDROID_SERIAL=<from adb devices> ./test_kernel.sh test.img    (Android running, USB debugging on)
set -u
IMG=${1:?image}; S=${ANDROID_SERIAL:?set ANDROID_SERIAL}; HERE=$(cd "$(dirname "$0")" && pwd); SHIM=$HERE/../tools/noreset.so
[ -f "$SHIM" ] || { echo "build tools/noreset.so first (docs/flashing-on-linux.md)"; exit 1; }
[ "$(head -c 8 "$IMG")" = 'ANDROID!' ] && [ "$(stat -c %s "$IMG")" -le 10485760 ] || { echo "bad image"; exit 1; }
[ "$(adb -s "$S" shell getprop ro.product.model | tr -d '\r\n')" = GT-S5280 ] || { echo "not a GT-S5280"; exit 1; }
hd() { LD_PRELOAD=$SHIM timeout "$1" heimdall "${@:2}" --stdout-errors; }
dl() { lsusb -d 04e8:685d > /dev/null; }
adb -s "$S" reboot download; for _ in $(seq 45); do dl && break; sleep 1; done; dl || { echo "no Download mode, nothing written"; exit 1; }
sleep 5; hd 45 print-pit --no-reboot 2>&1 | grep -q 'Partition Name: RECOVERY' || { echo "read check failed, nothing written"; exit 1; }
hd 200 flash --RECOVERY "$IMG" --resume > /dev/null 2>&1 || { echo "flash failed"; exit 1; }; echo "image written"
while dl; do sleep 0.3; done
timeout 100 adb -s "$S" wait-for-usb-device || exit 1
for _ in 1 2 3 4 5; do timeout 6 adb -s "$S" reboot recovery && break; sleep 0.3; done
for _ in $(seq 45); do
  # Android restores its own recovery during boot; if it was faster, leave that menu and let the user retry.
  R=$(adb devices | awk '$2=="recovery"{print $1; exit}')
  [ -n "$R" ] && { echo "stock recovery opened instead (Android restored it first); returning to Android, run this again"; adb -s "$R" reboot; exit 3; }
  python3 "$HERE/tsh.py" port > /dev/null 2>&1 && { sleep 1; printf '%s\n' 'cat /proc/version' 'cat /proc/uptime' 'cat /tmp/init.txt' | python3 "$HERE/tsh.py" 15; exit 0; }; sleep 1
done; echo "test system did not appear on USB; wait 3 minutes for the watchdog"; exit 2
