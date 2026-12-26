# Kernel tests

| | Test 1 | Test 2 |
|---|---|---|
| Source | `mint2g/kernel_mint2g` at `6e0493ff` | `mint2g/kernel_legacy_stock`, branch `stock-uni` |
| Version | 3.0.101 | 3.0.8 |
| Config | `mint2g_defconfig` + `kernel/test.fragment` | the phone's own config + the same options |
| Compiler | Ubuntu 14.04 gcc 4.7.3 (`kernel/Dockerfile`) | same |
| Result | **Froze at the model-number screen, no USB** | **Built, never run** |

Test 1 was started from RECOVERY with a small ramdisk (`kernel/test-init.sh`) that should have rebooted
after 5 minutes. It did not, so it probably froze before or very early in user space. No log was captured
and the cause is unknown.

Settings in test 1 that differ from both kernels known to start on this phone (stock and TWRP), and that
seem worth checking first: `CMDLINE_FROM_BOOTLOADER` off / `CMDLINE_EXTEND` on, and `ANDROID_RAM_CONSOLE` on.

The old postmarketOS port linked to this same commit and was also reported stuck at the bootloader logo.
Whether the cause is the same is not known.

The patches in `kernel/` only fix build errors with this compiler.
