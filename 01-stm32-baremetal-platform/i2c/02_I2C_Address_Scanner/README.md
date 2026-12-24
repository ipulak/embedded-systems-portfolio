# 02_I2C_Address_Scanner

## Scan `0x08–0x77`

Pair with [03_I2C_Slave_F407](../03_I2C_Slave_F407/). Start the F407 before resetting the Nucleo.

With only the F407 connected, expect 112 probes, 111 NACKs and `found_addresses[0] = 0x50`.

[Wiring and build instructions](../README.md) · [Application](Core/Src/main.c) · [Driver](Core/Src/i2c_driver.c) · [Interface](Core/Inc/i2c_driver.h)
