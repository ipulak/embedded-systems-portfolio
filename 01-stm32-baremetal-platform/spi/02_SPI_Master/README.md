# 02 SPI Master

**Target:** NUCLEO-F446RE

Polling full-duplex master. Pair with project 03. Sends 11 22 33 44 and expects A1 B2 C3 D4 (hex).

## Build and run

Import this folder using STM32CubeIDE: File → Import → General → Existing Projects into Workspace. Build the Debug configuration, create a local debug configuration for the correct ST-LINK and flash the board. Follow the [SPI wiring and lab sequence](../README.md).

This project does not require an .ioc file.

See Core/Inc/spi_driver.h, Core/Src/spi_driver.c and Core/Src/main.c for the interface, implementation and application.
