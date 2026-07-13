# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Embedded firmware for the **GD32F307xC** — a GigaDevice Cortex-M4F MCU (256K Flash, 96K RAM). The project implements a **DMA-driven USART serial driver** with circular buffers for interrupt-free TX queuing and continuous RX capture.

## Build & Flash Commands

```bash
make               # Build → build/template.elf, prints size summary
make clean         # Remove build/ directory
make flash         # Flash via OpenOCD + CMSIS-DAP (programs .bin to 0x08000000, then verifies and resets)
```

**Prerequisites**: `arm-none-eabi-gcc` on PATH, OpenOCD with CMSIS-DAP support. VSCode tasks are wired to `make` and `make clean`. Debug requires the **Cortex-Debug** extension; launch configuration expects env vars `ARM_GCC_PATH` and `OPENOCD_PATH`.

## Architecture (bottom-up)

### Layer 0 — CMSIS & Startup
`lib/CMSIS/` provides `core_cm4.h`, `system_gd32f30x.{h,c}` (clock init / `SystemCoreClock`), and `syscalls.c`. Startup is `lib/startup/startup_gd32f30x_cl.S` — defines the vector table and `Reset_Handler`.

### Layer 1 — Standard Peripheral Library (SPL)
`lib/GD32F30x_standard_peripheral/` — GigaDevice's vendor HAL. The `libopt.h` umbrella includes all peripheral headers. Key peripherals used: `rcu` (clock), `gpio`, `usart`, `dma`, `misc` (NVIC).

### Layer 2 — Board-level HAL (`inc/gd32f307c.h`, `src/gd32f307c.c`)
Maps `COM0`/`COM1` symbolic constants to specific hardware: USART instances, GPIO pins/ports, DMA channels, and IRQ numbers. Provides three functions:
- `gd_com_init(com)` — GPIO + USART init, 115200 baud
- `gd_com_dma_init(com)` — TX DMA (memory→peripheral, one-shot) and RX DMA (peripheral→memory, circular mode)
- `dma_tx_start(com, src, len)` — reprogram TX DMA memory address/count and enable the channel

### Layer 3 — Circular Buffer (`inc/circ_buf.h`)
Header-only, power-of-2 sized lock-free ring buffer. Producer (ISR/app) advances `head`, consumer (DMA completion ISR) advances `tail`. Key helpers: `circ_buf_space_to_end()` and `circ_buf_count_to_end()` return single-contiguous-chunk lengths for DMA transfers.

### Layer 4 — DMA Serial Driver (`inc/dma_serial.h`, `src/dma_serial.c`)
Wraps a USART with two ring buffers and DMA channels:
- **TX path**: App writes into `tx_ring` → if DMA idle, starts a transfer from ring to USART DATA register → DMA-FTF ISR triggers `dma_serial_tx_irq_handler()` → consumes from ring, starts next chunk if queued.
- **RX path** (incomplete): DMA in circular mode continuously fills `rx_buf_storage`. Half-transfer (HTF) and full-transfer (FTF) interrupts are enabled but handlers are not yet wired.

The ISR dispatch table is in `src/gd32f30x_it.c` — only `DMA0_Channel3_IRQHandler` (COM0 TX) is currently connected.

### Application (`src/main.c`)
Holds a static `dma_serial_t s` and demonstrates a TX write loop for a 20-byte test pattern.

## Key Design Details

- **Ring buffer sizing**: TX_BUF_SIZE (16) and RX_BUF_SIZE (1024) must be powers of 2 — the circular buffer uses `(index) & (size - 1)` for wrapping.
- **DMA TX is one-shot** (not circular): each transfer is reprogrammed with new address/count in the ISR. This is correct — TX data changes each time.
- **DMA RX is circular**: the DMA wraps automatically through the entire `rx_buf_storage`, and the CPU tracks `rx_last_head` + HT/TC flags to follow the DMA's position.
- **Linker script**: `ldscripts/gd32f307xC_flash.ld` — 256K flash at 0x08000000, 96K RAM at 0x20000000, 2K stack, 1K heap.
- **OpenOCD config**: `openocd.cfg` uses CMSIS-DAP, targets GD32F30x via `stm32f1x` flash driver (GD32 is STM32-compatible).

## Known Issues

- `dma_serial.c:5`: `static dma_serial_t *device[1]` should be `device[2]` — COM1 is indexed at `[1]`, causing a buffer overflow.
- `gd32f307c.c:15`: `COM_DMA_RX_IRQn` array is initialized with `{COM0_DMA_TX_CH, COM1_DMA_TX_CH}` instead of actual IRQ numbers.
- `gd32f307c.c:127`: `dma_rx_start()` calls `usart_dma_transmit_config()` instead of `usart_dma_receive_config()`.
- `dma_serial.c:7-9`: `_dma_rx_current_addr()` is a stub returning 0 — RX data tracking is not yet implemented.
- Only `COM0_TX` DMA ISR is wired into `gd32f30x_it.c`; COM0_RX and COM1 channels have no handlers.
