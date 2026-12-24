/*
 * i2c_driver.h
 *
 *  Created on: 23-Dec-2026
 *      Author: pulak_mac
 */

#ifndef INC_I2C_DRIVER_H_
#define INC_I2C_DRIVER_H_

#include "stm32f4xx.h"
#include <stdint.h>

void I2C_GPIO_Init(void);
void I2C_Init(void);
int I2C_MasterWrite(uint8_t address,
                    const uint8_t *data,
                    uint32_t length);

#endif /* INC_I2C_DRIVER_H_ */
