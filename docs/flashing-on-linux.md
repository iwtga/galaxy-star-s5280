# Flashing the GT-S5280 from Linux

Tested on one phone with Heimdall 2.0.2. At your own risk.

**Problem:** Heimdall fails with `Protocol initialisation failed`. On this phone the bootloader stopped
answering after Heimdall's USB reset.

**Fix:** `tools/noreset.c` replaces that reset with normal serial setup.

```
gcc -shared -fPIC -o noreset.so noreset.c -l:libusb-1.0.so.0 -ldl
LD_PRELOAD=./noreset.so heimdall print-pit --no-reboot
```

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
