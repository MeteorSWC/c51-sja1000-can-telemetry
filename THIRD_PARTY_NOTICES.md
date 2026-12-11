# Third-Party Licenses & Attributions

The **MIT License** (see `LICENSE`) applies only to the author's original application additions and modifications (`RECEIVER_MODE` dual-node compile switch, DS18B20 temperature acquisition and custom 4-frame CAN packetization / RX state-machine decoding in `sja.c`, `Timer2`-driven 4-digit multiplexed 7-segment display `display()` / `displayservice()`, interrupt priority configuration `Init_Cpu()`, and the 9600 bps UART baudrate adaptation in `RSCOM.h`).

Third-party and starter-template components retained in this repository (not re-licensed under the MIT License):

1. **Undergraduate CAN Bus Course / Development-Board Starter Template** (`SJA1000.h`, `RSCOM.h`, `Function.h`, and base scaffold in `sja.c`)
   - Notes: Provides the SJA1000 register map and PeliCAN driver routines, UART/Timer0 helpers, software delay helpers, and the base SJA1000 initialization, UART-to-CAN forwarding ISRs (`serial()`, `time_intt0()`), basic `ex0_int()` frame-read routine, and `SR.ES` (`0x40`) bus-error recovery scaffold in `sja.c` (adapted with `regx52.h` and 9600 bps UART timing by the author).
   - Terms: Retained with original course/development-board starter attribution; not re-licensed under MIT.

2. **Jiangxie Technology (江协科技) 8051 Educational Drivers** (`DS18B20.c`, `DS18B20.h`, `OneWire.c`, `OneWire.h`)
   - Source: https://jiangxiekeji.com/download.html
   - Notes: DS18B20 digital temperature sensor and 1-Wire bit-banging drivers from Jiangxie Technology's open 8051 educational tutorials.
   - Copyright & Terms: Copyright of the original tutorial code belongs to Jiangxie Technology (openly shared for personal learning and project use; not re-licensed under MIT).
