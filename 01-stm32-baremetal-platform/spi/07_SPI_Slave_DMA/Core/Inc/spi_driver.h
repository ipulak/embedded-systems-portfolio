/*
 * spi_driver.h
 *
 *  Created on: 21-Dec-2026
 *      Author: pulak_mac
 */

#ifndef INC_SPI_DRIVER_H_
#define INC_SPI_DRIVER_H_

#include "stm32f407xx.h"
#include <stdbool.h>

void spi2_slave_init(void);
void spi2_dma_init(void);

bool spi2_slave_dma_transfer(
    const uint8_t *tx_buffer,
    uint8_t *rx_buffer,
    uint32_t length);

#endif /* INC_SPI_DRIVER_H_ */
