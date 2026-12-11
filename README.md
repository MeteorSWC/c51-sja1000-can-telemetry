# 8051 + SJA1000 CAN Bus Temperature Telemetry Node

A dual-node **CAN 2.0 (125 kbps, PeliCAN mode)** communication project built on **STC89C52 + SJA1000 CAN controller + CTM8251 transceiver**. One firmware codebase supports both the **Sensor Sender Node** and the **Display Receiver Node** via a compile-time mode switch (`RECEIVER_MODE`).

---

## System Overview

- **Hardware Stack**: `STC89C52` + `SJA1000` (external memory-mapped at `0x7F00`, 16 MHz crystal) + `CTM8251` isolated CAN transceiver + `DS18B20` 1-Wire temperature sensor + 4-digit 7-segment LED display.
- **CAN Bus Configuration**: PeliCAN mode, **125 kbps** (`BTR0 = 0x03`, `BTR1 = 0x1C` @ 16 MHz), interrupt-driven RX via External Interrupt 0 (`EX0`), automatic bus-error recovery when `SR.ES` (`0x40`) is asserted.
- **Dual-Role Single Codebase (`sja.c`)**:
  - **Sender Mode** (default, `#define RECEIVER_MODE` commented out): Periodically reads temperature from DS18B20, displays it locally, transmits a framed temperature packet over CAN + UART debug port (`9600 bps`).
  - **Receiver Mode** (uncomment `#define RECEIVER_MODE` in `sja.c`): Listens for incoming CAN frames via `EX0` ISR, decodes the temperature payload, mirrors received bytes to UART, and updates the 4-digit 7-segment display (`XX.X C`) using a `Timer2` multiplexing ISR.

---

## Custom CAN Telemetry Frame Format

The sender transmits 4 sequential single-byte CAN data frames per reading:

| Byte Index | Value | Meaning |
| :--- | :--- | :--- |
| Frame 0 | `0xFF` | Start-of-packet delimiter |
| Frame 1 | `0x00`–`0x7F` | Temperature integer part (°C) |
| Frame 2 | `0x00`–`0x09` | Temperature tenth-degree digit (`0.1 °C`) |
| Frame 3 | `0xFE` | End-of-packet delimiter (triggers display refresh) |

---

## Repository Structure

```text
c51-sja1000-can-telemetry/
├── sja.c                   # Main application (Sender/Receiver switch, ISRs, 7-seg scan)
├── SJA1000.h               # SJA1000 register map, baudrate tables & PeliCAN driver routines
├── RSCOM.h                 # UART (9600 bps) & Timer0 initialization helpers
├── Function.h              # Software delay utilities
├── DS18B20.c / DS18B20.h   # DS18B20 temperature sensor driver
├── OneWire.c / OneWire.h   # 1-Wire bus bit-banging driver
├── sja.uvproj              # Keil C51 uVision project
├── sja.code-workspace      # VS Code EIDE workspace
├── .eide/                  # EIDE build configuration
├── LICENSE
├── THIRD_PARTY_NOTICES.md
└── README.md
```

---

## Build & Usage

1. Open `sja.uvproj` in **Keil C51** or `sja.code-workspace` in **VS Code + EIDE** (configure your local Keil C51 toolchain path in EIDE).
2. **Build Sender Node**: Keep `//#define RECEIVER_MODE` commented in `sja.c`, build, and flash to Node A.
3. **Build Receiver Node**: Uncomment `#define RECEIVER_MODE` in `sja.c`, rebuild, and flash to Node B.
4. Connect `CANH`/`CANL` between Node A and Node B (with 120 Ω bus termination) and monitor UART (`9600 8N1`) for debug frames.

> **Note**: No custom `STARTUP.A51` is included; Keil C51 automatically links its built-in default 8051 startup routine when building the project.

## License & Attribution

- **Author's Code**: The **MIT License** in [LICENSE](LICENSE) applies **only** to the author's original additions and modifications: `RECEIVER_MODE` dual-node compile switch, DS18B20 temperature acquisition and custom 4-frame CAN packetization / RX state-machine decoding (`sja.c`), `Timer2`-driven 4-digit multiplexed 7-segment display (`display()` / `displayservice()`), interrupt priority configuration (`Init_Cpu()`), and 9600 bps UART baudrate adaptation (`RSCOM.h`).
- **Third-Party & Starter Components** (not re-licensed under MIT; details in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)):
  - **Course / Development-Board CAN Starter Template**: `SJA1000.h`, `RSCOM.h`, `Function.h`, and the base SJA1000 init, UART-to-CAN forwarding ISRs (`serial()`, `time_intt0()`), basic `ex0_int()` frame-read routine, and `SR.ES` (`0x40`) bus-error recovery scaffold in `sja.c`.
  - **Jiangxie Technology (江协科技)**: `DS18B20.c`, `DS18B20.h`, `OneWire.c`, and `OneWire.h` ([https://jiangxiekeji.com/download.html](https://jiangxiekeji.com/download.html)), copyright retained by Jiangxie Technology.