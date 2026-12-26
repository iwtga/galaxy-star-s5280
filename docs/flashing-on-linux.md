# Flashing the GT-S5280 from Linux

**Problem:** Heimdall can reset the phone's USB connection before the handshake. This phone's bootloader stops
answering after that, and Heimdall reports `Protocol initialisation failed`.

Read-only `print-pit` tests on one phone, one run each, except that the packaged version failed three times:

| Heimdall | System | Resets? | Handshake |
|---|---|---|---|
| packaged 2.0.2-2build2 | Linux Mint 22.3 | yes | fails |
| current git (`8f3044d`) | Linux Mint 22.3 | no | **works** |
| current git | Ubuntu 24.04 (container) | yes | fails |
| current git with `--no-usb-reset` | Ubuntu 24.04 (container) | no | **works** |

**Fix, in order of preference:**

1. Not on Ubuntu itself: build current [Heimdall](https://git.sr.ht/~grimler/Heimdall). It resets only on Ubuntu.
2. On Ubuntu: build it with `heimdall/0001-add-no-usb-reset.patch` and pass `--no-usb-reset`. Not part of Heimdall.
3. Keep the packaged version and preload `tools/noreset.c`, which skips the reset (the scripts here do this):

```
gcc -shared -fPIC -o noreset.so noreset.c -l:libusb-1.0.so.0 -ldl
LD_PRELOAD=./noreset.so heimdall print-pit --no-reboot
```

An earlier version of this page did not say that current Heimdall already works on most distributions.

- Each start of Download mode accepts one handshake. Use `--resume` for later commands, or start it again.
- Replugging the cable does not restart Download mode; removing the battery does.
- One laptop USB port never worked and another worked every time, so try a different port.
- `tools/read_pit.py out.pit` reads the partition table without Heimdall. It only sends read requests.

## Recovery

- The 2016 TWRP 3.0 build for `mint2g` (`twrp-3.0-20160217-mint2g.tar.md5`, MD5
  `225e25c199fd9632d3bebe19423fc5f3`) starts on the single-SIM model.
- Stock Android runs `/system/etc/install-recovery.sh` at boot and puts its own recovery back.
- `tools/enter_twrp.sh` gets into a new recovery without buttons by rebooting early in Android's start.
  It is a tidied copy of the script used here; the published version itself has not been run.

## Warning: a recovery that freezes can trap the phone

The "start recovery" request survived removing the battery. With a frozen image in RECOVERY the phone kept
returning to it, and only reflashing through Download mode (Volume Down + Home + Power) fixed it.
Do not test unproven images there if your buttons are unreliable.
