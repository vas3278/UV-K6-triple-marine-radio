# Triple Marine UV-K6 V3 bench candidate
Application-only raw BIN, linked at 0x08002800, 118 KiB limit, 16 KiB RAM.
The pinned reference uses raw application BIN and UV Studio (https://armel.github.io/uvstudio/#flash), not the legacy V1 XOR/CRC packer.
Do not use V1 flashing tools or a full-chip erase. Back up original calibration and external flash first using a compatible reference/service firmware. This candidate is unverified on hardware and does not establish compatibility with every V3 bootloader revision.
TX is inhibited and external flash writes are disabled, including reference settings migration. USB is disabled; UART TDR4 remains. Intended only for initial display/RX/timing bench validation, not a full-function release. Confirm exact board and recovery path before flashing.
Artifact includes raw BIN, link map and SHA256/geometry manifest. No TX or flash-write enabling macros are set.

UI contract: arrows UP/DOWN select the virtual radio; numeric 1..3 are reserved outside numeric entry. Hold MENU for 600 ms to open the menu. TX and external writes remain disabled. CI must pass all host tests before publishing a bench candidate.
