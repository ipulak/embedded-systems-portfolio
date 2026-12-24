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

#define I2C_RX_BUFFER_SIZE 16U

extern volatile uint8_t slave_rx_buffer[I2C_RX_BUFFER_SIZE];
void I2C_Slave_GPIO_Init(void);
int I2C_Slave_Init(uint8_t address);
void I2C_Slave_Poll(void);

extern volatile uint32_t slave_addr_count;
extern volatile uint32_t slave_stop_count;
extern volatile uint32_t slave_rx_count;
extern volatile uint8_t slave_rx_data;
extern volatile uint32_t slave_tx_count;
extern volatile uint32_t slave_nack_count;

#define I2C_REGISTER_COUNT 4U

extern volatile uint8_t slave_register_map[I2C_REGISTER_COUNT];

extern volatile uint8_t slave_selected_register;
extern volatile uint8_t slave_last_tx_data;

#endif /* INC_I2C_DRIVER_H_ */
