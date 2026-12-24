# 05_I2C_Slave_MultiByte

## Write three bytes

Pair with [05_I2C_Master_MultiByte](../05_I2C_Master_MultiByte/). Start the F407 before resetting the Nucleo.

`write_result = 1` and the first three bytes of `slave_rx_buffer` are `11 22 33` (hex).

[Wiring and build instructions](../README.md) · [Application](Core/Src/main.c) · [Driver](Core/Src/i2c_driver.c) · [Interface](Core/Inc/i2c_driver.h)
