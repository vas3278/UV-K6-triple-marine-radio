# V3 external flash: write gate
PY25Q16 is 2 MiB with 4 KiB erase sectors. Reference EEPROM mapping:
- 0x000000–0x008FFF: channels, names, attributes
- 0x009000–0x00AFFF: VFO and settings
- 0x010000–0x010FFF: protected calibration sector
- 0x011000–0x011FFF: boot logo
- 0x018000–0x01FFFF: RX/TX log
Other regions may be occupied by multiboot firmware/config banks and overlays.
No region is allocated to Triple Marine until the full map is verified.
Do not reuse V1 EEPROM offsets as physical addresses.
Storage writes remain unimplemented; platform readiness must fail.
Before enabling writes, reserve independent erase sectors for redundant banks,
verify power-loss recovery, and preserve a full original flash backup.
