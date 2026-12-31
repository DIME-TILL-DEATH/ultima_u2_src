# TinyUSB for Ultima U2

This directory contains a vendored device-only subset of [TinyUSB 0.18.0](https://github.com/hathach/tinyusb/tree/86ad6e56c1700e85f1c5678607a762cfe3aa2f47), upstream commit 86ad6e56c1700e85f1c5678607a762cfe3aa2f47, MIT [license](LICENSE). Original source hierarchy and copyright headers preserved. The SDK's existing libusb GNUmakefile compiles real .c files directly; no .c includes, no Git submodule or automatic upstream updates. Only CDC, MSC, audio, device core, common FIFO, FreeRTOS/none OSAL and STM32 Synopsys DWC2 are included. Host classes, other MCU ports and examples are not imported.

## Local changes to retain on upstream update

- common/tusb_common.h: TU_CP_LIBC(name) selection for tu_memclr, tu_memset_s, tu_memcpy_s. Defaults to C ABI (global qualified in C++).
- class/cdc/cdc_device.h: same selection for tud_cdc_n_write_str.
- device/dcd.h: same selection for setup-event copy.
- portable/synopsys/dwc2/dwc2_stm32.h: endpoint count and FIFO size fallback macros for older STM32F4 CMSIS in SDK_embedded, formerly in .c wrappers. On STM32F4, `dwc2_ahb_clock_hz()` reads `RCC_GetClocksFreq().HCLK_Frequency` through StdPeriph for turnaround and remote wakeup; SDK_embedded does not provide the CMSIS SystemCoreClock variable. No additional cached clock or SDK changes. The STM32F4 controller table is FS-only (rhport 0, OTG_FS_IRQn, four endpoint numbers, 1280 bytes FIFO). If the older CMSIS does not define USB_OTG_FS_PERIPH_BASE, fall back to the same 0x50000000 address used by the legacy ST USB library (RM0090). Never allow HS to occupy rhport 0 just because its CMSIS macro is present.

- portable/synopsys/dwc2/dcd_dwc2.c: F405 uses GCCFG.NOVBUSSENS, not the newer GOTGCTL B-valid override. PA9 remains the application's cable-presence input. Force device mode and wait the legacy driver's 50 ms interval before device register configuration and attach.

This subset comes from CP100FX STM32 commit 77f8485. F4-specific workarounds above remain conditional. Ultima uses the F7 branch with [SDK interrupt and clock bindings](../include/stm32f7xx.h) and [OTG FS port](../application/usb/hardware.cc). The C++ wrapper uses the global C ABI.

Local U2 change in class/audio/audio_device.c releases both direct FIFO mutexes on deinit. Preserve it until the upstream deinit handles reconnects.

See [USB architecture](../../../docs/usb.md). Run bash tests/usb/run.sh from the repository root and rebuild the firmware after any vendor update.
