# LCD panels

Samsung's shipped kernel (XXANG1) handles two panel IDs. The published source has one setup sequence and expects ID
`0x60b4`, so it prints `Failed to attach LCD Panel!`. That message is harmless on the BOE panel.

| ID (command `0x04`) | Panel | Setup |
|---|---|---|
| `0x61bcd1` | BOE | same as `lcd_ili9341_boe_mint.c`; used by the phone tested here |
| `0x6199d0` | CPT | below; also the default for unknown IDs |

CPT sequence, read from the shipped kernel. **Not tested: the phone here has the BOE panel.** Command, then data:

```
CF 00 F9 30
ED 64 03 12 81
E8 85 00 78
CB 39 2D 00 34 02
F7 20
EA C3 00
C0 22
C1 10
C5 35 3D
C7 00
35 00
36 08
3A 05
26 01
B5 0F 0F 0A 14
B1 00 19
B4 02
B6 0A C2
F6 01 30 00
F2 02
E0 0F 1D 1A 0B 0E 06 49 76 39 08 13 06 0B 03 00
E1 00 1D 21 03 0F 03 35 24 46 04 0C 0B 34 37 0F
11            then wait 120 ms
29            then wait 20 ms
2C
```
