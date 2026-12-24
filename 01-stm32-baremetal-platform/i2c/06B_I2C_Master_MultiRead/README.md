# 06B_I2C_Master_MultiRead

## Read three bytes

Pair with [06B_I2C_Slave_MultiTransmit](../06B_I2C_Slave_MultiTransmit/). Start the F407 before resetting the Nucleo.

`read_result = 1` and `master_rx_buffer` contains `11 22 33` (hex).

[Wiring and build instructions](../README.md) · [Application](Core/Src/main.c) · [Driver](Core/Src/i2c_driver.c) · [Interface](Core/Inc/i2c_driver.h)
