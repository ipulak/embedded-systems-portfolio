# 07 SPI Slave DMA

**Target:** STM32F407G-DISC1

Full-duplex DMA slave, arming receive before transmit and waiting for master clocks. Pair with project 06. Completion is polled and the slave has no bounded timeout if clocks stop.

## Build and run

Import this folder using STM32CubeIDE: File → Import → General → Existing Projects into Workspace. Build the Debug configuration, create a local debug configuration for the correct ST-LINK and flash the board. Follow the [SPI wiring and lab sequence](../README.md).

The CubeMX configuration is retained as reference only; do not regenerate code over the register-level implementation.

See Core/Inc/spi_driver.h, Core/Src/spi_driver.c and Core/Src/main.c for the interface, implementation and application.
