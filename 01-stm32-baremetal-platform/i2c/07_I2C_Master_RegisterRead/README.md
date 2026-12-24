# 07_I2C_Master_RegisterRead

## Read a virtual register

Pair with [07_I2C_Slave_VirtualSensor](../07_I2C_Slave_VirtualSensor/). Start the F407 before resetting the Nucleo.

Write index `0x02`, issue a repeated START and read `master_register_data = 0x25`.

[Wiring and build instructions](../README.md) · [Application](Core/Src/main.c) · [Driver](Core/Src/i2c_driver.c) · [Interface](Core/Inc/i2c_driver.h)
