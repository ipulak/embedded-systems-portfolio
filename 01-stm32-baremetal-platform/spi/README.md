# STM32 SPI driver labs

Seven register-level SPI2 projects for a progressive bare-metal firmware portfolio. HAL is retained for platform initialization, timing and GPIO helpers; SPI transactions use direct CMSIS register access.

| Lab | Board | Approach |
|---|---|---|
| [01_SPI_Master_Loopback](01_SPI_Master_Loopback/) | NUCLEO-F446RE | Single-board loopback |
| [02_SPI_Master](02_SPI_Master/) | NUCLEO-F446RE | Polling master |
| [03_SPI_Slave_F407](03_SPI_Slave_F407/) | STM32F407G-DISC1 | Polling slave |
| [04_SPI_Slave_Interrupt](04_SPI_Slave_Interrupt/) | STM32F407G-DISC1 | Interrupt slave |
| [05_SPI_Master_Interrupt](05_SPI_Master_Interrupt/) | NUCLEO-F446RE | Interrupt master / foreground service |
| [06_SPI_Master_DMA](06_SPI_Master_DMA/) | NUCLEO-F446RE | DMA master / polled completion |
| [07_SPI_Slave_DMA](07_SPI_Slave_DMA/) | STM32F407G-DISC1 | DMA slave / polled completion |

## Hardware and wiring

Master: NUCLEO-F446RE. Slave: STM32F407G-DISC1. With power removed, connect the GPIO pins directly using suitable jumper wires; both boards must share GND. Both use 3.3 V logic. Power each board through its own USB port; do not tie their power rails together.

| Master GPIO | Slave GPIO | SPI2 signal |
|---|---|---|
| PB12 | PB12 | NSS / CS (master GPIO output, slave hardware NSS) |
| PB13 | PB13 | SCK |
| PB14 | PB14 | MISO |
| PB15 | PB15 | MOSI |
| GND | GND | Common reference |

For lab 01 only, connect PB15 to PB14 on the master and leave the second board disconnected. Use the actual GPIO names on the board pinout, not Arduino D-number assumptions. A logic analyser can sample SCK, MOSI, MISO and CS, with common ground.

## Build and execution

Each lab is a self-contained STM32CubeIDE project with its own Core sources, startup code, linker scripts and CMSIS/HAL vendor files and license notices. Import the project folder using File → Import → General → Existing Projects into Workspace. Build Debug. Configure the correct ST-LINK serial number locally when debugging two boards, with distinct GDB server ports. Start the slave before initiating master transactions. Do not regenerate code over these register-level labs.

Labs 02–07 use matching Mode 0 configurations. The master sends 11 22 33 44 and the slave responds A1 B2 C3 D4 (hex); verify the receive buffers and pass/fail counters in the debugger. The loopback project uses Mode 3 in its checked-in application.

## DMA details

SPI2 RX: DMA1 Stream 3, channel 0, peripheral-to-memory. SPI2 TX: DMA1 Stream 4, channel 0, memory-to-peripheral. Both use 8-bit data and increment memory addresses. Arm RX first, then TX. Check both transfer-complete flags, check errors, disable SPI DMA requests and streams during cleanup, and respect SPI transaction completion before releasing CS.

## Validation and next steps

See [validation results and limitations](VALIDATION.md). The next projects are DMA-interrupt completion, bounded recovery from partial transactions, and W25Q32 flash integration. These labs are learning examples rather than production-qualified drivers.
