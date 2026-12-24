# 04_I2C_Master_Write

## Write one byte

Pair with [03_I2C_Slave_F407](../03_I2C_Slave_F407/). Start the F407 before resetting the Nucleo.

`write_result = 1`, `slave_rx_data = 0xAB` and one address, receive and STOP event each.

[Wiring and build instructions](../README.md) · [Application](Core/Src/main.c) · [Driver](Core/Src/i2c_driver.c) · [Interface](Core/Inc/i2c_driver.h)
