# Unreliable eMMC reads on one phone

The phone kept restarting until a factory reset. Later, from TWRP with caches dropped, two partitions
returned different data on every read, slowly (0.4-0.8 MB/s) and with no read error:

- `mmcblk0p23` (DSP_BACKUP)
- `mmcblk0p24` (MODEM_BACKUP)

The main copies (`DSP`, `modem`) were stable and matched Samsung's firmware, as were the other boot, NV and
EFS partitions re-read. This suggests worn or faded flash, but a link to the restarts is not proven.

To check a phone, hash the same partition several times with
`echo 3 > /proc/sys/vm/drop_caches` in between. Different hashes mean unreliable storage.
