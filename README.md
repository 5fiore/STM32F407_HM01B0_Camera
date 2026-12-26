# Low-Level HM01B0 Image Sensor Driver for STM32F407 microcontroller

Bare-metal/LL C driver for acquiring 8-bit monochrome RAW frames from an **Arducam HM01B0** CMOS image sensor on an **STM32F407VGT6 (STM32F4-Discovery)** without external RAM or a dedicated DCMI interface. Developed as a BSc thesis in Electronic and Telecommunications Engineering at the University of Bologna (July 2026).

> **Note:** Inline source comments are written in Italian; architecture, pinout, and verification notes are documented in English below.

## Key Features & Results

- **1-bit serial capture via SPI1 (RX-Only Slave):** On the Arducam HM01B0 PCB, data pins `D4–D7` are unconnected (NC). Rather than polling/DMA-sampling a GPIO pin at `PCLK = 24 MHz`, `SPI1` operates as a hardware deserializer (`LSB-first`, 8-bit), reducing DMA request rate from `24 MHz` to `3 MHz` (8x fewer bus requests and no CPU bit-shifting).
- **Line-base double buffered reception solve SRAM limits:** Full `324×324` frames (`~102.5 KiB`) cannot be double-buffered inside the `192 KiB` total SRAM (of which `64 KiB` CCMRAM is inaccessible to DMA). A `DMA2_Stream2` circular double buffer (`2 × 326 B = 652 B`, accounting for 2 leading black pipeline bytes + 324 active pixels) captures lines on the fly.
- **Real-time cropping & alternating downsampling:** Frames are cropped both vertically and horizontally. Then, within the output central window, only one line every two is retained and half of its pixels are discarted, alternating even/odd column toggle (`toggle_rows`). Therefore,`324×324` input is reduced directly to **`96×96` (`9216 B`)**.
- **Triple buffered transmission allows 10.00 FPS streaming:** Three `9218 B` buffers (`2 B` header + `9216 B` payload) handle timing mismatch between reception and transmission, which is slower. With this implementation, the physical UART/USB-to-TTL throughput ceiling is reached (`921600 bps`).
- **Bus-matrix-aware buffering:** reception buffers live in `SRAM2` (`0x2001C000`) while transmission buffers are allocated in `SRAM1` (`0x20000000`) via custom linker sections (`.sram2_bss`, `.sram1_bss`). Both RX (`DMA2_Stream2` + `SPI1`) and TX (`DMA2_Stream6` + `USART6`) are confined to `APB2`, leaving `DMA1`, `APB1`, and the `while(1)` main loop completely free for application code.
- **Total static buffer footprint:** `28,306 B` (`27,654 B` in `SRAM1` + `652 B` in `SRAM2`) — **14.4% of total `192 KiB` SRAM** (`21.6%` of the `128 KiB` DMA-accessible SRAM).

## Hardware Setup & Pinout

| HM01B0 / Host Signal  | STM32F407 Pin | Peripheral / Mode                      | Notes                                        |
| :-------------------- | :------------ | :------------------------------------- | :------------------------------------------- |
| `PCLK`                | `PA5`         | `SPI1_SCK` (Slave, RX-Only, LSB-first) | Hardware deserializer clock                  |
| `D0`                  | `PA7`         | `SPI1_MOSI` (Slave, RX-Only, 8-bit)    | 1-bit data (`D4–D7` NC)                      |
| `SCL`                 | `PB6`         | `I2C1_SCL`                             | 7-bit slave address `0x24`                   |
| `SDA`                 | `PB7`         | `I2C1_SDA`                             | 7-bit slave address `0x24`                   |
| `VSYNC`               | `PE1`         | `EXTI1` (Falling edge, Pull-down)      | Frame boundary sync                          |
| `HREF` *(debug only)* | `PE2`         | `EXTI2` (Falling edge, Pull-down)      | Timing measurement / row counter             |
| USB-to-TTL `RXD`      | `PC6`         | `USART6_TX` (`921600 bps`, 8N1)        | `PC7` reserved in `.ioc`, unused (`MODE_TX`) |

![System Block Diagram](docs/block_diagram.jpg)

## Timing & Bandwidth Analysis

- **Sensor timing (defaults: `LINE_LENGTH_PCK = 370`, `FRAME_LENGTH_LINES = 562`, `PCLK = 24 MHz`, 1-bit = 8 cycles/px):**
  - Line period: `370 × 8 / 24 MHz = 123.33 µs` 
  - Received frame period $T_{rx}= 562 × 123.33 µs = 69.31 ms$ → **`~14.43 FPS`**
  - CPU window between `DMA2_Stream2` `TC2` interrupts (2 lines): `246.67 µs` = **`41,440` CPU cycles** @ `168 MHz`
- **Serial link bottleneck (`921600 bps`, 10 bits/byte, `9218 B/frame`):**
  - Transmitted frame period $T_{tx} = (9218 × 10) / 921600 = 100.02 ms$ → **`~10.00 FPS`** max

## Wire Protocol & Host Viewer

Each frame starts with a 2-byte sync header (`0x55 0xAA`) followed by `9216` raw 8-bit grayscale pixels (`96×96`).

```bash
pip install -r host/requirements.txt
python3 host/hm01b0_viewer.py
```

*(Adjust `SERIAL_PORT` in `hm01b0_viewer.py` if not using `/dev/ttyUSB0`.)*

### Validation

Tested in HM01B0 **Walking 1's Test Pattern Mode** (with ISP blocks `BLC`, `STAT`, `AEG` disabled and gains locked to `1×`) to verify bit integrity and alternating row-toggle downsampling, then with live real-scene capture — achieving stable **10.00 FPS**.

![Walking 1's Test Pattern Validation](docs/walking_ones.png)

## Build Instructions

1. Import the project folder into **STM32CubeIDE** (configured for `STM32F407VGTx`, `STM32Cube FW_F4 V1.28.3`, GCC toolchain).
2. Ensure the custom linker script (`STM32F407VGTX_FLASH.ld` defining `.sram1_bss` and `.sram2_bss`) is selected in project linker settings.
3. Build and flash via the on-board ST-LINK.
4. Connect the USB-to-TTL adapter (`PC6 → RXD`, common `GND`) and launch `host/hm01b0_viewer.py`.

## Attribution & License

- Original driver code (`hm01b0.c`, `hm01b0.h`, `host/hm01b0_viewer.py`): **MIT License** (see `LICENSE`).
- CubeMX-generated HAL/LL/startup/linker boilerplate retains **STMicroelectronics** license terms.
- Sensor register concepts and host-sync framing were inspired by [ArduCAM/RPI-Pico-Cam](https://github.com/ArduCAM/RPI-Pico-Cam/tree/master/rp2040_hm01b0).