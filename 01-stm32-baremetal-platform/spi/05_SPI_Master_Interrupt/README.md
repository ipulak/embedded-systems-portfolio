# 05 SPI Master Interrupt

**Target:** NUCLEO-F446RE

Interrupt-driven master with nonblocking transfer start and foreground service. Uses an inter-byte delay to allow the interrupt slave to prepare the next response. Pair with project 04.

## Build and run

Import this folder using STM32CubeIDE: File → Import → General → Existing Projects into Workspace. Build the Debug configuration, create a local debug configuration for the correct ST-LINK and flash the board. Follow the [SPI wiring and lab sequence](../README.md).

This project does not require an .ioc file.

See Core/Inc/spi_driver.h, Core/Src/spi_driver.c and Core/Src/main.c for the interface, implementation and application.
