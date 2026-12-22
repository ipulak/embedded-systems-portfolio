# 03 SPI Slave F407

**Target:** STM32F407G-DISC1

Polling full-duplex slave. Pair with project 02. Prepares each response byte before waiting for master clocks; checks the four received bytes.

## Build and run

Import this folder using STM32CubeIDE: File → Import → General → Existing Projects into Workspace. Build the Debug configuration, create a local debug configuration for the correct ST-LINK and flash the board. Follow the [SPI wiring and lab sequence](../README.md).

The CubeMX configuration is retained as reference only; do not regenerate code over the register-level implementation.

See Core/Inc/spi_driver.h, Core/Src/spi_driver.c and Core/Src/main.c for the interface, implementation and application.
