# Headless Linux on the Galaxy Star

A small BusyBox system that runs entirely from RAM and is used over the USB cable. No screen or buttons needed
once it is running. It uses under 10 MB of the 459 MB of memory. It does not touch the phone's storage, except that
`wifi` briefly mounts the system partition read-only to copy the Wi-Fi firmware.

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
| `wifi on`, `scan`, `join`, `status`, `off` | Wi-Fi, see below |
| `stay` | keep running; otherwise it returns to Android after 60 minutes |
| `android` | restart into Android |

- The network link carried about 14 MB/s in one test. The phone offers no router or DNS, so the computer keeps its
  own internet connection.
- **There is no password.** Anyone who can reach the USB link has root. Do not bridge it to another network.
  The status page answers only the USB computer, not devices on Wi-Fi.
- A watchdog restarts the phone into Android if the system hangs for a minute.

## Limits

- Android normally restores its own recovery at the next boot, so the image must be written again each time.
  It does not start by itself at power-on.
- Nothing is saved: files disappear at restart.
- Programs here cannot look up host names through the C library (it is linked statically). `nslookup` has its own lookup.
- Sound, camera and modem are untested.

## Wi-Fi

The BCM4330 works with the `bcmdhd` driver from Samsung's source, built as a module, and `wpa_supplicant` 2.11.
Broadcom's firmware is not included; it is copied from the phone's own system partition into RAM.

- Tested: loading the firmware, scanning (4 to 6 networks found), and a clear error for an unknown network.
- **Not yet tested: joining a real network.** `wifi join` asks for the name and password (WPA2) and keeps only the
  derived key, in RAM.
- Without its address file the driver gives every phone the address 00:22:33:44:55:66, so `wifi` sets a random one
  at each start.
- This 2013 driver and firmware get no security updates. Use a guest network if you have one.

## Without a battery?

Not with this kernel, judging by its source; not yet tested on the phone. In `drivers/power/spa_power.c` a full
battery and a missing battery both end in `spa_set_charge(SPA_CMD_DISCHARGE)`, which turns the RT9532 charger
off. With no battery, that should leave the phone without power. Whether the bootloader starts without a battery is unknown.
For permanent use, remember that a battery kept full and warm for months can swell.
