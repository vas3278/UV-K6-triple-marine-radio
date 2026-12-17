# RT880G keyboard mapping — EXP090
Stock G V1.12 decoder 080126A4..08012792. All 16 one-hot masks decoded. Names follow RT890 driver/key.h enum (https://github.com/OEFW-community/RT-890-custom-firmware/blob/main/driver/key.h), not physical board verification.

| Mask | Code | Key | Output | Input |
|---|---|---|---|---|
| 0001 | 1 | 1 | PB10 | PC10 |
| 0002 | 4 | 4 | PB10 | PC11 |
| 0004 | 7 | 7 | PB10 | PC12 |
| 0008 | 14 | STAR | PB10 | PD2 |
| 0010 | 2 | 2 | PB2 | PC10 |
| 0020 | 5 | 5 | PB2 | PC11 |
| 0040 | 8 | 8 | PB2 | PC12 |
| 0080 | 0 | 0 | PB2 | PD2 |
| 0100 | 3 | 3 | PB1 | PC10 |
| 0200 | 6 | 6 | PB1 | PC11 |
| 0400 | 9 | 9 | PB1 | PC12 |
| 0800 | 15 | HASH | PB1 | PD2 |
| 1000 | 10 | MENU | PB0 | PC10 |
| 2000 | 11 | UP | PB0 | PC11 |
| 4000 | 12 | DOWN | PB0 | PC12 |
| 8000 | 13 | EXIT | PB0 | PD2 |

OEM also maps 0x1111 to STAR (14), 0x8888 to HASH (15); other unrecognized masks return 0xFF. Reason for composite masks unknown; keep distinct from normal one-hot handling. Corrects prior partial mapping of 0x2000 (11 UP) and completes all keys. No target writes. Physical labels and side keys require verification.
