# Platform boundary

Shared production algorithms are enumerated in triple/core.mk. Existing TrRxIO,
TrTxIO and TrProbeIO are the RF abstraction interfaces; TrKey and TrDisplayView
are the input and presentation boundary. Do not fork the core per radio.

Each target.mk selects MCU, startup, linker, packer and adapter objects.
The legacy board/driver/app/UI sources remain in their original locations
until their dependencies are isolated. The legacy integration/runtime_hw/probe_hw
objects are explicitly owned by uvk6-v1. No source relocation or behavior change
is intended in this step.

New backends must supply monotonic time, RX tune/sample/audio mute, TX safe
start/stop and permission checks, keyboard/PTT, display, battery, storage and
telemetry. Preserve calibration and enforce hardware-specific TX limits.
No dummy backend may produce a flashable image.
