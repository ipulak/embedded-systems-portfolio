/*
 * i2c_driver.h
 *
 *  Created on: 23-Dec-2026
 *      Author: pulak_mac
 */

#ifndef INC_I2C_DRIVER_H_
#define INC_I2C_DRIVER_H_

#include "stm32f407xx.h"
#include <stdint.h>

void I2C_Slave_GPIO_Init(void);
int I2C_Slave_Init(uint8_t address);
void I2C_Slave_Poll(void);

extern volatile uint32_t slave_addr_count;
extern volatile uint32_t slave_stop_count;
extern volatile uint32_t slave_rx_count;
extern volatile uint8_t slave_rx_data;

#endif /* INC_I2C_DRIVER_H_ */
