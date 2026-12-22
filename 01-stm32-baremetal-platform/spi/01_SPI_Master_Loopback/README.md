# 01 SPI Master Loopback

**Target:** NUCLEO-F446RE

Single-board polling loopback; PB15 MOSI connected to PB14 MISO. The checked-in main selects Mode 3; the driver supports selecting the SPI mode. TX byte 0x96 must be returned on RX.

## Build and run

Import this folder using STM32CubeIDE: File → Import → General → Existing Projects into Workspace. Build the Debug configuration, create a local debug configuration for the correct ST-LINK and flash the board. Follow the [SPI wiring and lab sequence](../README.md).

This project does not require an .ioc file.

Inspect spi_tx_byte, spi_rx_byte, spi_last_status and the pass/fail counters. Capture SCK and MOSI/MISO with the logic analyser.

See Core/Inc/spi_driver.h, Core/Src/spi_driver.c and Core/Src/main.c for the interface, implementation and application.
