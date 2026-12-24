# STM32 I²C labs

Eight NUCLEO-F446RE master projects share five STM32F407 Discovery slave examples. Each project uses CMSIS registers for I²C1 transactions and the STM32 HAL for board startup. The master runs once per reset. The slave polls continuously.

## Choose a pair

| Exercise | Nucleo master | F407 slave | Expected result |
|---|---|---|---|
| Probe address `0x50` | [01_I2C_Master_Basic](01_I2C_Master_Basic/) | [03_I2C_Slave_F407](03_I2C_Slave_F407/) | `probe_result = 1` |
| Scan `0x08–0x77` | [02_I2C_Address_Scanner](02_I2C_Address_Scanner/) | [03_I2C_Slave_F407](03_I2C_Slave_F407/) | With only the F407 connected, expect 112 probes, 111 NACKs and `found_addresses[0] = 0x50`. |
| Write one byte | [04_I2C_Master_Write](04_I2C_Master_Write/) | [03_I2C_Slave_F407](03_I2C_Slave_F407/) | `write_result = 1`, `slave_rx_data = 0xAB` and one address, receive and STOP event each. |
| Write three bytes | [05_I2C_Master_MultiByte](05_I2C_Master_MultiByte/) | [05_I2C_Slave_MultiByte](05_I2C_Slave_MultiByte/) | `write_result = 1` and the first three bytes of `slave_rx_buffer` are `11 22 33` (hex). |
| Read one byte | [06_I2C_Master_Read](06_I2C_Master_Read/) | [05_I2C_Slave_Transmit](05_I2C_Slave_Transmit/) | `read_result = 1` and `master_rx_data = 0xA5`. |
| Read three bytes | [06B_I2C_Master_MultiRead](06B_I2C_Master_MultiRead/) | [06B_I2C_Slave_MultiTransmit](06B_I2C_Slave_MultiTransmit/) | `read_result = 1` and `master_rx_buffer` contains `11 22 33` (hex). |
| Read a virtual register | [07_I2C_Master_RegisterRead](07_I2C_Master_RegisterRead/) | [07_I2C_Slave_VirtualSensor](07_I2C_Slave_VirtualSensor/) | Write index `0x02`, issue a repeated START and read `master_register_data = 0x25`. |
| Recover from an address NACK | [08_I2C_Error_Recovery](08_I2C_Error_Recovery/) | [07_I2C_Slave_VirtualSensor](07_I2C_Slave_VirtualSensor/) | Leave `0x51` unused. Expect `bad_address_result = 0`, then `recovery_read_result = 1` and `recovery_data = 0xA5` from register `0x00` at `0x50`. |

## Wire the boards

| Signal | Nucleo | F407 | Analyzer |
|---|---|---|---|
| SCL | PB8 | PB8 | D0 |
| SDA | PB9 | PB7 | D1 |
| Ground | GND | GND | GND |

Wire with power off. Use a common ground and a pull-up on each signal to one 3.3 V supply. For short jumpers at 100 kHz, 4.7 kΩ per line is a starting point if pull-ups are absent. Power each board by USB and keep their supply outputs separate.

## Build and run

1. In STM32CubeIDE, use **File → Import → General → Existing Projects into Workspace**. Select the two directories in one row above. Each contains its own startup code, linker scripts, CMSIS and HAL.
2. Build both projects. Select the correct ST-Link for each board. Run the F407 first and leave it running outside breakpoints.
3. Run or reset the Nucleo once. Inspect the variables listed above after the master reaches its final loop. Reset the slave first if you need fresh counters.
4. For a trace, start PulseView before resetting the Nucleo. Select 4 MHz and 20 M samples for a five-second window. Add the I²C decoder with D0 as SCL and D1 as SDA.

For a command-line build, put Arm GNU tools with newlib-nano on PATH and run `./build.sh` from this directory. Each project writes its ELF to its own ignored `build/` folder. The script does not flash hardware.

## Validation

All 13 standalone projects compiled and linked with Arm GNU 14.3. The bundled HAL flash extension reports unused parameter warnings with `-Wextra`. The table gives expected results. Two earlier bench captures are included for comparison.

- [Address probe](captures/probe.sr) shows a write to address `0x50`, ACK and STOP without a payload.
- [Single-byte write](captures/lab04-write.sr) shows START, `0x50` write, ACK, `0xAB`, ACK and STOP.

Open either file in PulseView or run `sigrok-cli -i captures/lab04-write.sr -P i2c:scl=0:sda=1`. The decoder displays the seven-bit address. The corresponding write byte on the wire is `0xA0`.

Lab 08 exercises a second transaction after a missing address. It does not test a physically stuck SDA line. The [sensor monitor capstone](capstone/) remains planned.
