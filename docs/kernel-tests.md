# Running a self-built kernel on the GT-S5280

A kernel built from source starts on this phone, with screen console, touch, eMMC and USB working.
It is Samsung's vendor kernel (3.0.8) with small fixes, not mainline Linux. Tested on one phone.

## What was needed

| Problem | Fix |
|---|---|
| Freeze early in boot when built with gcc 4.7 | `-mno-unaligned-access` in `arch/arm/Makefile` |
| Console text full of gaps | Flush the framebuffer from the CPU caches in `sprd_lcdc_refresh()` |
| Red and blue swapped in programs that trust the driver | Report ABGR (red 0, green 8, blue 16) in `sprdfb_main.c`, matching the controller setup |
| Two build errors with this compiler | `.fpu neon` in `arch_asm.S`; normal return in `sc8810_read_cpsr()` |

All are in `kernel/stock-uni.patch`. The same source and config froze without the compiler flag and started
every time with it. Console output appears only after a pan (`echo 0,0 > /sys/class/graphics/fb0/pan`),
because the panel keeps its last picture until refreshed.

Before the cache flush, pixels still in the CPU cache showed as gaps:

<img src="../images/console-before-cache-fix.jpg" width="240" alt="Console text with missing horizontal strips">

With all fixes, the touch test shows correct colours:

<img src="../images/touch-test.jpg" width="280" alt="Touch test with labelled red, green and blue bars, red targets and a finger-drawn yellow line">

## Try it

You need Linux, git, docker, adb, Heimdall 2.0.2, Python 3 and a phone running stock Android with USB debugging.

```
gcc -shared -fPIC -o tools/noreset.so tools/noreset.c -l:libusb-1.0.so.0 -ldl
kernel/build.sh ~/s5280-build
ANDROID_SERIAL=<serial> testkit/test_kernel.sh ~/s5280-build/test.img
echo dmesg | testkit/tsh.py
```

This overwrites the RECOVERY partition; stock Android restores its own recovery on a later normal boot.
The phone shows a touch test and returns to Android after 5 minutes. If the stock recovery menu
opens instead, Android restored it first: reboot and run the script again. **Keep the stock recovery image and working buttons at hand.**

## Results

| Source | Flag | Result |
|---|---|---|
| `mint2g/kernel_legacy_stock`, `stock-uni` at `7ff84174` (3.0.8) | no | froze, watchdog returned the phone |
| same | yes | **starts** |
| `mint2g/kernel_mint2g` at `6e0493ff` (3.0.101) | no | froze |
| same, plus an early watchdog | yes | **froze before the watchdog was armed; needed Download mode** |

Do not test the 3.0.101 source from RECOVERY as it is. The cause of its freeze is unknown. The old postmarketOS
port linked to that commit and was also reported stuck at the logo; whether the cause is the same is not known.

Under the working kernel, with the test program in `testkit/init.c`:

| Part | Result |
|---|---|
| Screen, eMMC detection, USB serial | work |
| Touch (`ist30xx`, multitouch protocol B, 0..240 x 0..320) | works; five targets hit within 10 pixels per axis |
| Menu, Home, Back, volume down, volume up | work (key codes 139, 102, 158, 114, 115) |
| Accelerometer (`k3dh`) | driver registers; data not tested |
| Wi-Fi, sound, camera, modem | not tested |

## Watchdog: getting back without buttons

The "start recovery" request can survive removing the battery, so a frozen image traps the phone. The patch asks
for a normal boot and arms the PMIC watchdog in the board's `init_early`:

| Address | Value | Meaning |
|---|---|---|
| `0xffff7f24` | `0` | clear upload mode |
| `0xffff7f30` | `0x12345678` | do not enter charging mode |
| `0xffff7f34` | `0x12345670` | next boot is normal |
| `0x82000600` | set bits 2, 8, 10 | enable watchdog clocks |
| `0x82000060` | `0xE551` | unlock |
| `0x82000044`, `0x82000040` | high, low 16 bits | timeout in 32768 Hz ticks |
| `0x82000048` | set bit 1 | start |

Set by hand to 10 s from a running system, it reset the phone after 10 s and Android started. The test program keeps
resetting it to 60 s, so a hang there also ends in Android. It cannot help if a
kernel freezes before `init_early`.

## Boot details

- The bootloader ignores the command line in the boot image and passes its own, including `root=/dev/ram0 rw init=/init`.
- `sc8810_fixup()` in the board file renames its `console=` and appends `console=ttyS1,115200n8`.
- Kernel text is at physical `0x04508000`, virtual `0xc4508000`.
