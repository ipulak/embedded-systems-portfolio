# 04 SPI Slave Interrupt

**Target:** STM32F407G-DISC1

Interrupt-driven slave. Receives through RXNE interrupts, preloads the first response byte, and advances through a four-byte buffer. Pair with project 05.

## Build and run

Import this folder using STM32CubeIDE: File → Import → General → Existing Projects into Workspace. Build the Debug configuration, create a local debug configuration for the correct ST-LINK and flash the board. Follow the [SPI wiring and lab sequence](../README.md).

The CubeMX configuration is retained as reference only; do not regenerate code over the register-level implementation.

See Core/Inc/spi_driver.h, Core/Src/spi_driver.c and Core/Src/main.c for the interface, implementation and application.
