#!/sbin/busybox sh
# GT-S5280 kernel test: show progress on screen, offer adb, always go back to Android.
export PATH=/sbin:/system/bin LD_LIBRARY_PATH=/sbin
B=/sbin/busybox
($B sleep 300; $B sync; $B reboot -f) &
$B mount -t proc proc /proc
$B mount -t sysfs sysfs /sys
$B mount -t devtmpfs devtmpfs /dev && DEV=ok || DEV=failed
$B mkdir -p /dev/pts /dev/socket
$B mount -t devpts devpts /dev/pts
$B mount -t tmpfs tmpfs /tmp
say() { echo "$*" >> /tmp/progress.txt; echo "$*" > /dev/tty0; echo "s5280test: $*" > /dev/kmsg; echo 0,0 > /sys/class/graphics/fb0/pan; }
for b in /sys/class/backlight/*/brightness; do echo 160 > $b; done
echo 0 > /sys/class/graphics/fb0/blank
say "GT-S5280 kernel test 2"
say "$($B uname -r)"
say "devtmpfs: $DEV"
say "storage: $($B ls /dev/block /dev 2>/dev/null | $B grep -c mmcblk0) nodes"
A=/sys/class/android_usb/android0
echo 0 > $A/enable; echo 18D1 > $A/idVendor; echo 4EE7 > $A/idProduct
echo adb > $A/functions; echo S5280TEST > $A/iSerial; echo GT-S5280-test > $A/iProduct; echo 1 > $A/enable
/sbin/adbd > /tmp/adbd.txt 2>&1 &
say "usb: $($B cat $A/state 2>&1)"
$B dmesg > /tmp/dmesg.txt; $B chmod 644 /tmp/*
i=0
while :; do i=$((i+5)); $B sleep 5; $B dmesg > /tmp/dmesg.txt; say "up ${i}s, Android at 300s"; done
