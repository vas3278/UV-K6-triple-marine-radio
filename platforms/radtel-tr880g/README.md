# RADTEL RT-880G (historical target ID radtel-tr880g)
Community reverse engineering identifies AT32F423RCT7-7, Cortex-M4F,
256 KiB flash and 48 KiB SRAM. Confirm on the actual G board before linking
an application. The port build uses Cortex-M4 soft-float ABI until clock/FPU
startup is implemented. Both BK4819 paths require independent verification.

## Build
Run `python3 platforms/radtel-tr880g/build.py` with the same pinned ARM GCC
14.2 toolchain as UV-K6. CI compiles and relocatably links the production
sources from triple/core.mk; reports ELF attributes, size and unresolved
symbols. This is a port object, not executable firmware. The root Makefile
guard stays enabled to prevent use of the DP32G030 linker and packer.

## Hardware integration gate
- Confirm MCU marking, bootloader application origin, vector table and image
  packaging using an original RT-880G firmware and flasher.
- Map power latch, GPIO, clocks, LCD, keys/PTT and both BK4819 buses.
- Map RF routing, PA enable, audio routing, ADC and calibration.
- Map external NOR and protect existing channel/calibration sectors.
- Implement TrPlatformIO callbacks, startup and linker script.
- Validate on hardware; only then emit firmware BIN and switch CI to full build.

## References
- https://github.com/rampa069/RT880-misc (CPU.md, Protocol.md; community findings)
- https://github.com/rampa069/RT880-flasher
- https://github.com/ArteryTek/AT32F423_Firmware_Library
- https://github.com/OEFW-community/RT-890-custom-firmware (related model only)
