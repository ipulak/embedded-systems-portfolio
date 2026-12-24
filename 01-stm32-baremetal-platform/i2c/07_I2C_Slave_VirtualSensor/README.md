# 07_I2C_Slave_VirtualSensor

## Read a virtual register

Pair with [07_I2C_Master_RegisterRead](../07_I2C_Master_RegisterRead/). Start the F407 before resetting the Nucleo.

Write index `0x02`, issue a repeated START and read `master_register_data = 0x25`.

## Recover from an address NACK

Pair with [08_I2C_Error_Recovery](../08_I2C_Error_Recovery/). Start the F407 before resetting the Nucleo.

Leave `0x51` unused. Expect `bad_address_result = 0`, then `recovery_read_result = 1` and `recovery_data = 0xA5` from register `0x00` at `0x50`.

[Wiring and build instructions](../README.md) · [Application](Core/Src/main.c) · [Driver](Core/Src/i2c_driver.c) · [Interface](Core/Inc/i2c_driver.h)
