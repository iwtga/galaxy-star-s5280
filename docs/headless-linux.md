# Headless Linux on the Galaxy Star

A small BusyBox system that runs entirely from RAM and is used over the USB cable. No screen or buttons needed
once it is running. It uses about 7 MB of the 459 MB of memory and never mounts the phone's storage.

**Read the warnings in [kernel-tests.md](kernel-tests.md) first.** Installing it overwrites the RECOVERY partition.
Tested on one phone.

## Build and start

```sh
./kernel/build.sh /tmp/star            # kernel, needs git and docker
./system/build.sh /tmp/star            # BusyBox system, writes /tmp/star/linux.img
ANDROID_SERIAL=<serial> ./testkit/test_kernel.sh /tmp/star/linux.img
./system/check.sh                      # 8 checks from the computer
```

## Use

| From the computer | What it does |
|---|---|
| `picocom /dev/ttyACM0` | root shell (the port number may differ) |
| http://10.52.80.1 | status page |
| `curl http://10.52.80.1/cgi-bin/status` | the same as JSON |
| `uptime \| curl --data-binary @- http://10.52.80.1/cgi-bin/say` | show text on the phone's screen |

| On the phone's shell | What it does |
|---|---|
| `say TEXT` | show text on the screen |
| `screen on [seconds]`, `screen off` | backlight; any button also lights it for a minute |
| `stay` | keep running; otherwise it returns to Android after 60 minutes |
| `android` | restart into Android |

- The network link carried about 14 MB/s in one test. The phone offers no router or DNS, so the computer keeps its
  own internet connection.
- **There is no password.** Anyone who can reach the USB link has root. Do not bridge it to another network.
- A watchdog restarts the phone into Android if the system hangs for a minute.

## Limits

- Android normally restores its own recovery at the next boot, so the image must be written again each time.
  It does not start by itself at power-on.
- Nothing is saved: files disappear at restart.
- Wi-Fi is not running. The driver (`bcmdhd`) is a module that this build leaves out, and it needs Broadcom's firmware
  from the phone's own system partition. Sound, camera and modem are untested.

## Without a battery?

Not with this kernel, judging by its source; not yet tested on the phone. In `drivers/power/spa_power.c` a full
battery and a missing battery both end in `spa_set_charge(SPA_CMD_DISCHARGE)`, which turns the RT9532 charger
off. With no battery, that should leave the phone without power. Whether the bootloader starts without a battery is unknown.
For permanent use, remember that a battery kept full and warm for months can swell.
