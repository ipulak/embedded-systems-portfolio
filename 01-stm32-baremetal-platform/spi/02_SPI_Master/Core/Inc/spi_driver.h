#ifndef SPI_DRIVER_H
#define SPI_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f446xx.h"

typedef enum
{
    SPI_MODE_0 = 0U, /* CPOL = 0, CPHA = 0 */
    SPI_MODE_1 = 1U, /* CPOL = 0, CPHA = 1 */
    SPI_MODE_2 = 2U, /* CPOL = 1, CPHA = 0 */
    SPI_MODE_3 = 3U  /* CPOL = 1, CPHA = 1 */
} spi_mode_t;

typedef enum
{
    SPI_STATUS_OK = 0,
    SPI_STATUS_TIMEOUT = -1,
    SPI_STATUS_BAD_ARGUMENT = -2,
    SPI_STATUS_NOT_IMPLEMENTED = -3
} spi_status_t;

void spi2_init(spi_mode_t mode);

spi_status_t spi2_transfer_byte(uint8_t tx_data,
                                uint8_t *rx_data,
                                uint32_t timeout);

void spi2_cs_assert(void);
void spi2_cs_deassert(void);
spi_status_t spi2_transfer_buffer(
    const uint8_t *tx_buffer,
    uint8_t *rx_buffer,
    uint32_t length,
    uint32_t timeout);

#endif /* SPI_DRIVER_H */
