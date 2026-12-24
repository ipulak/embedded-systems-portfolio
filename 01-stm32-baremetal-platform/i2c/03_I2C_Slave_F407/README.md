# 03_I2C_Slave_F407

## Probe address `0x50`

Pair with [01_I2C_Master_Basic](../01_I2C_Master_Basic/). Start the F407 before resetting the Nucleo.

`probe_result = 1`

## Scan `0x08–0x77`

Pair with [02_I2C_Address_Scanner](../02_I2C_Address_Scanner/). Start the F407 before resetting the Nucleo.

With only the F407 connected, expect 112 probes, 111 NACKs and `found_addresses[0] = 0x50`.

## Write one byte

Pair with [04_I2C_Master_Write](../04_I2C_Master_Write/). Start the F407 before resetting the Nucleo.

`write_result = 1`, `slave_rx_data = 0xAB` and one address, receive and STOP event each.

[Wiring and build instructions](../README.md) · [Application](Core/Src/main.c) · [Driver](Core/Src/i2c_driver.c) · [Interface](Core/Inc/i2c_driver.h)
