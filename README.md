# OmniWatch (Omnitrix v1.1)

Wearable smartwatch firmware built on an **STM32F407VGT6** microcontroller using **FreeRTOS** and **C++**, featuring an **LVGL** graphical interface, periodic **IMU** sampling and motion estimation, and a multi-interface **Command-Line Interface (CLI)** over UART and USB CDC.

---

## Architecture Overview

### FreeRTOS Task Layout
| Task Name | Stack (Words) | Priority | Role |
| :--- | :---: | :---: | :--- |
| `Display Task` (`gui_task`) | 2048 | `Idle + 3` | Drives the LVGL user interface and screen updates |
| `Uart CLI Task` (`cli_task`) | 700 | `Idle + 3` | Processes interactive CLI commands over `USART1` via `InterfaceIO` |
| `USB CDC CLI Task` (`cli_task`) | 800 | `Idle + 3` | Processes interactive CLI commands over USB CDC via `InterfaceIO` |
| `IMU Task` (`imu_task`) | 512 | `Idle + 2` | Acquires accelerometer and gyroscope data over I2C/SPI |
| `ALGO Task` (`algo_task`) | 512 | `Idle + 2` | Computes orientation, acceleration, velocity, and position estimates |

### On-Demand Telemetry Streaming (`Atomic Flag + Queue` Pattern)
To avoid flooding the CLI queues when telemetry is not being inspected, data streaming uses a lightweight atomic-flag and FreeRTOS queue handshake:
1. A CLI command (`imu_samples` or `algo_out`) resets its output queue (`cliPrintSampleQ` or `cliAlgoQ`) and updates an `std::atomic` request flag (`printSamples` or `cliAlgoRequest`) using `memory_order_release`.
2. Producer tasks (`imu_task` / `algo_task`) check the atomic flag and push samples to the corresponding queue only while an active mode is requested.
3. The CLI task blocks on `xQueueReceive()` and prints formatted telemetry until `Enter` is pressed, at which point it resets the atomic flag back to `none`.

---

## CLI Commands

Both UART (`USART1`) and USB CDC share the same `CmdLineInterface` dispatcher via polymorphic `InterfaceIO` stream wrappers:

| Command | Arguments | Description | Status |
| :--- | :--- | :--- | :---: |
| `list` | — | Lists all registered CLI commands and implementation status | Implemented |
| `display_time` | `[c]` | Prints current RTC date/time once, or continuously (`c`) until `Enter` | Implemented |
| `cpu_monitor` | `<once\|continue>` | Displays per-task CPU% (via `TIM2` runtime counter) and stack high-water mark (`uxTaskGetSystemState`) | Implemented |
| `imu_samples` | `[current\|avg\|20Hz\|help]` | Streams live 6-axis accelerometer and gyroscope readings | Implemented |
| `algo_out` | `<none\|orientation\|acceleration\|velocity\|location>` | Streams 3-axis algorithm estimates from `algo_task` | Implemented |
| `clear` | — | Clears the ANSI terminal screen (`\033[2J\033[H`) | Implemented |
| `uart` | `<baudrate>` | Validates baud rate configuration (queue dispatch pending) | Partial |
| `wifi` | `list \| add_wifi \| remove_wifi` | Wireless credential management commands | Unimplemented |
| `mqtt` | — | MQTT client configuration commands | Unimplemented |
| `update` | — | Enters firmware update mode | Unimplemented |

---

## Hardware & Peripherals (`STM32F407VGT6`)
- **Interfaces:** `USART1` (interrupt-driven RX queue `User_Uart_Queue`), `USB_DEVICE` (CDC virtual COM port), `I2C1`, `SPI1`, `SPI2`, `DMA`
- **Timers:** `TIM2` free-running hardware timer configured for FreeRTOS runtime task CPU profiling
- **Toolchain:** STM32CubeIDE / ARM GCC (`HAL` + `LL` drivers), FreeRTOS, LVGL

---

## Build & Run
1. Open the project in **STM32CubeIDE** (or build via the generated `Makefile` with `arm-none-eabi-gcc`).
2. Flash the firmware to the **STM32F407VGT6** target.
3. Connect a serial terminal (`115200 8N1`) to `USART1` or the USB CDC port and run `list` to inspect available commands.
