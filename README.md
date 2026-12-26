# Samsung Galaxy Star (single SIM) GT-S5280: hardware notes

<img src="images/console-working.jpg" width="300" alt="Galaxy Star showing text from a self-built Linux 3.0.8 kernel">

*A self-built kernel running on the phone. [How to repeat it](docs/kernel-tests.md).*

The hardware details were read from a stock phone over adb, without root. Items marked *unconfirmed* are inferred.

| Item | Value |
|---|---|
| Product / device | `mintssxx` / `mintss` (the public dual-SIM dump is `mint`) |
| Firmware | Android 4.1.2, `JZO54K.S5280XXANG1` |
| Kernel | Linux 3.0.8, `sp8810`, runs as a guest of the VLX hypervisor (`CONFIG_NKERNEL=y`) |
| CPU | ARM Cortex-A5 (part 0xc05), one core, NEON |
| RAM visible to Linux | 470244 kB |
| eMMC | Samsung (manfid 0x15) `S5U00M`, 3817472 KiB |
| GPU | Mali-300 |
| Display | 240x320; ILI9341 panel driver enabled in the config (`ILI9341_BOE_MINT`) |
| Touch | Imagis `ist30xx`, bit-banged I2C bus 4, address 0x50 |
| Accelerometer | ST `k3dh`, bus 0, address 0x19 |
| Fuel gauge | ST `STC3115`, bus 3, address 0x70 |
| Charger | Richtek RT9532 (from interrupt names) |
| Wi-Fi | Broadcom, `bcmdhd` driver over SDIO |

## Partitions

| Partition | Name | Size (KiB) | Mounted at |
|---|---|---|---|
| mmcblk0p1 | ProductInfo1 | 3840 |  |
| mmcblk0p2 | ProductInfo2 | 3840 |  |
| mmcblk0p3 | ProductInfo3 | 5120 |  |
| mmcblk0p4 | DSP | 5120 |  |
| mmcblk0p5 | KERNEL | 10240 |  |
| mmcblk0p6 | RECOVERY | 10240 |  |
| mmcblk0p7 | modem | 10240 |  |
| mmcblk0p8 | reserved | 512 |  |
| mmcblk0p9 | SBL1 | 2048 |  |
| mmcblk0p10 | SBL2 | 2048 |  |
| mmcblk0p11 | PARAM | 8192 |  |
| mmcblk0p12 | FIXNV1 | 3840 |  |
| mmcblk0p13 | FIXNV2 | 3840 |  |
| mmcblk0p14 | RUNTIMENV1 | 3840 |  |
| mmcblk0p15 | RUNTIMENV2 | 3840 |  |
| mmcblk0p16 | FOTA | 256 |  |
| mmcblk0p17 | SEC | 256 |  |
| mmcblk0p18 | Odin | 256 |  |
| mmcblk0p19 | efs | 10240 | /efs |
| mmcblk0p20 | CSC | 524288 | /cache |
| mmcblk0p21 | system | 917504 | /system |
| mmcblk0p22 | HIDDEN | 131072 |  |
| mmcblk0p23 | DSP_BACKUP | 5120 |  |
| mmcblk0p24 | MODEM | 10240 |  |
| mmcblk0p25 | userdata | 2121728 | /data |
| mmcblk0p26 | PIT | 8 |  |
| mmcblk0p27 | MD5HDR | 1024 |  |

## I2C devices

| Bus-address | Driver name |
|---|---|
| 0-0019 | k3dh |
| 1-0021 | sensor_sub |
| 1-003c | sensor_main |
| 3-0070 | stc3115 |
| 4-0050 | sec_touch |

## Notes for porters

- The stock kernel has no `DEVTMPFS`, `CGROUPS`, `NAMESPACES` or `FHANDLE`.
- Linux depends on VLX for the modem link and some virtual devices (see `XIRQ` entries), so a mainline
  kernel would need to boot natively or handle that hypervisor. *Unconfirmed* which is practical.
- Raw data: `data/kernel.config`, `data/iomem.txt`, `data/interrupts.txt`.

## More

- [Flashing from Linux](docs/flashing-on-linux.md): Heimdall workaround, TWRP, and a warning about frozen images
- [Running a self-built kernel](docs/kernel-tests.md): what was needed, how to repeat it, and a warning
- [Headless Linux](docs/headless-linux.md): a small system in RAM, used over USB (shell, network, status page)
- [LCD panels](docs/lcd-panels.md): the two panel types and their setup
- [Storage fault](docs/storage-fault.md): unreliable eMMC reads

## About this work

Done on one phone in December 2026 with AI assistance (Claude Code). Nura (formerly postmarketOS) does not
accept AI-assisted contributions, so please do not copy this text or code there.
Kernel patches are GPL-2.0, like the kernel. No firmware or partition dumps are included.
