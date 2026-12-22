# 06 SPI Master DMA

**Target:** NUCLEO-F446RE

Full-duplex DMA master, with software polling of DMA completion and error flags, timeout and cleanup. Pair with project 07. Includes a startup negative-test harness and temporary fault-injection flags.

## Build and run

Import this folder using STM32CubeIDE: File → Import → General → Existing Projects into Workspace. Build the Debug configuration, create a local debug configuration for the correct ST-LINK and flash the board. Follow the [SPI wiring and lab sequence](../README.md).

This project does not require an .ioc file.

The test flag mechanisms are intentionally preserved from the lab. Remove or conditionally compile them for production. See [validation results](../VALIDATION.md).

See Core/Inc/spi_driver.h, Core/Src/spi_driver.c and Core/Src/main.c for the interface, implementation and application.
