# Existing DP32G030 backend; keep original source locations during migration.
RADIO_MCU := DP32G030
RADIO_CPU := cortex-m0
RADIO_LINKER := firmware.ld
RADIO_PACKER := fw-pack.py
RADIO_ADAPTER_OBJS := triple/integration.o triple/runtime_hw.o triple/probe_hw.o
