#!/bin/sh
# Build flash images independently of an Eclipse workspace.
set -eu
cd "$(dirname "$0")"
for lab in 0*_I2C_*; do
    (
        cd "$lab"
        case "$lab" in
            *Slave*) chip=STM32F407xx ;;
            *) chip=STM32F446xx ;;
        esac
        mkdir -p build
        echo "Building $lab"
        arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard \
            -std=gnu11 -Og -g3 -Wall -Wextra -ffunction-sections -fdata-sections \
            -D"$chip" -DUSE_HAL_DRIVER -ICore/Inc -IDrivers/STM32F4xx_HAL_Driver/Inc \
            -IDrivers/STM32F4xx_HAL_Driver/Inc/Legacy -IDrivers/CMSIS/Include \
            -IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
            Core/Src/*.c Core/Startup/*.s Drivers/STM32F4xx_HAL_Driver/Src/*.c \
            -T *_FLASH.ld --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections \
            -o "build/$lab.elf"
        arm-none-eabi-size "build/$lab.elf"
    )
done
