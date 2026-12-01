# RADTEL TR-880G — port scaffold

Status: not buildable; hardware not yet verified.
Inventory MCU, RF IC(s), LCD controller/resolution, keyboard matrix, PTT,
PA control, EEPROM/flash and calibration layout, bootloader and update format.
Determine whether independent RF paths exist; do not assume three physical RX.
Implement adapters for existing TrRxIO/TrTxIO/TrProbeIO and display/input model.
First test host core, then target startup, display, input, RX, storage and
finally TX on a suitable load. No legacy UV-K6 packed binary is compatible by assumption.
