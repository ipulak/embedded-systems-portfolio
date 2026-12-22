#include "spi_driver.h"

/*
 * SPI2 pin assignment on NUCLEO-F446RE:
 *   PB13 / D13 -> SPI2_SCK  (AF5)
 *   PB14 / D12 -> SPI2_MISO (AF5)
 *   PB15 / D11 -> SPI2_MOSI (AF5)
 *
 * Loopback connection:
 *   PB15 (MOSI) connected to PB14 (MISO)
 */


void spi2_init(spi_mode_t mode)
{
    /* Enable GPIOB and SPI2 peripheral clocks. */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;

    /* Making PB12 high initially */
    GPIOB->BSRR = (1U << 12);

    /* Configure PB12 as output mode */
    GPIOB->MODER &= ~(3U << 24);
    GPIOB->MODER |= (1U << 24);

    /* Configure PB12 output type, speed and pull resistors.
     * Output type - push-pull
     * Speed - Low Speed
     * Pull register - no pull */
    GPIOB->OTYPER &= ~(1U << 12);
    GPIOB->OSPEEDR &= ~(3U << 24);
    GPIOB->PUPDR &= ~(3U << 24);

    /* Configure PB13, PB14 and PB15 for alternate function mode. */
    GPIOB->MODER &= ~(3U << (13 * 2));
    GPIOB->MODER |= (2U << (13 * 2));

    GPIOB->MODER &= ~(3U << (14 * 2));
    GPIOB->MODER |= (2U << (14 * 2));

    GPIOB->MODER &= ~(3U << (15 * 2));
    GPIOB->MODER |= (2U << (15 * 2));

    /* Select AF5 for PB13, PB14 and PB15. */
    GPIOB->AFR[1] &= ~(0xFU << 20);
    GPIOB->AFR[1] |=  (5U << 20);

    GPIOB->AFR[1] &= ~(0xFU << 24);
    GPIOB->AFR[1] |=  (5U << 24);

    GPIOB->AFR[1] &= ~(0xFU << 28);
    GPIOB->AFR[1] |=  (5U << 28);

    /* Configure output type, speed and pull resistors.
     * Output type - push-pull
     * Speed - High Speed
     * Pull register - no pull */
    GPIOB->OTYPER &= ~(7U << 13);
    GPIOB->OSPEEDR &= ~(0x3FU << 26);
    GPIOB->OSPEEDR |= (2U << (13U * 2U)) |
    		          (2U << (14U * 2U)) |
					  (2U << (15U * 2U));

    GPIOB->PUPDR &= ~(0x3FU << 26);

    /* Configure SPI2->CR1 while SPE is clear:
     * master, software NSS, 8-bit, MSB first, full duplex,
     * baud-rate divide-by-64, and the requested SPI mode.
     */

    SPI2->CR1 &= ~SPI_CR1_SPE;
    SPI2->CR1 |= SPI_CR1_MSTR;

    /* software controls NSS, internal NSS is high */
    SPI2->CR1 |= SPI_CR1_SSM | SPI_CR1_SSI;

    /* setting baud-rate divided by 64 */
    SPI2->CR1 &= ~SPI_CR1_BR;
    SPI2->CR1 |= SPI_CR1_BR_2;
    SPI2->CR1 |= SPI_CR1_BR_0;

    /* configuring CPOL and CPHA */
    SPI2->CR1 &= ~(SPI_CR1_CPOL | SPI_CR1_CPHA);

    switch (mode)
    {
    	case SPI_MODE_0:
    		/* both already cleared */
    		break;
    	case SPI_MODE_1:
    		SPI2->CR1 |= SPI_CR1_CPHA;
    		break;
    	case SPI_MODE_2:
    		SPI2->CR1 &= ~SPI_CR1_CPHA;
    		SPI2->CR1 |= SPI_CR1_CPOL;
    		break;
    	case SPI_MODE_3:
    		SPI2->CR1 |= (SPI_CR1_CPHA | SPI_CR1_CPOL);
    		break;
    	default:
    		/* keep both cleared/ mode-0 */
    		break;
    }

    /* 8-bit Data frame */
    SPI2->CR1 &= ~ SPI_CR1_DFF;

    /* Send most-significant bit first */
    SPI2->CR1 &= ~SPI_CR1_LSBFIRST;

    /* Two-line full duplex communication */
    SPI2->CR1 &= ~SPI_CR1_RXONLY;
    SPI2->CR1 &= ~SPI_CR1_BIDIMODE;

    /* Enable SPI2 by setting SPE only after configuration. */
    SPI2->CR1 |= SPI_CR1_SPE;
}

spi_status_t spi2_transfer_byte(uint8_t tx_data,
                                uint8_t *rx_data,
                                uint32_t timeout)
{
    (void)tx_data;
    (void)timeout;

    if (rx_data == 0)
    {
        return SPI_STATUS_BAD_ARGUMENT;
    }

    *rx_data = 0U;

    /* Wait for TXE with a bounded timeout. */
    uint32_t remaining = timeout;

    while ((SPI2->SR & SPI_SR_TXE) == 0U)
		{
			if (remaining == 0U)
			{
				return SPI_STATUS_TIMEOUT;
			}

			remaining--;
		}
    *(__IO uint8_t *)&SPI2->DR = tx_data;

    /* Write tx_data to the 8-bit view of SPI2->DR. */
    remaining = timeout;

    while ((SPI2->SR & SPI_SR_RXNE) == 0U)
    	{
    		if (remaining == 0U)
    		{
    			return SPI_STATUS_TIMEOUT;
    		}
    		remaining--;
    	}

    /* Read the byte returned through MISO */
    *rx_data = *(__IO uint8_t *)&SPI2->DR;

    /* Wait until the pysical transfer is complete */
    remaining = timeout;

    while ((SPI2->SR & SPI_SR_BSY) != 0U)
    {
    	if (remaining == 0)
    	{
    		return SPI_STATUS_TIMEOUT;
    	}
    	remaining--;
    }

    return SPI_STATUS_OK;
}

void spi2_cs_assert(void)
{
	/* Making PB12 as low */
	GPIOB->BSRR = (1U << (12U + 16U));
}

void spi2_cs_deassert(void)
{
	/* Making PB12 as high */
	GPIOB->BSRR = (1U << 12);
}

spi_status_t spi2_transfer_buffer(
    const uint8_t *tx_buffer,
    uint8_t *rx_buffer,
    uint32_t length,
    uint32_t timeout)
{

	spi_status_t status;

	/* Validate input parameters */
	if ((tx_buffer == 0) ||
		(rx_buffer == 0) ||
		(length == 0U))
	{
		return SPI_STATUS_BAD_ARGUMENT;
	}

	/* Transfer bytes sequentially */
	for (uint32_t i = 0U; i < length; i++)
	{
		status = spi2_transfer_byte(tx_buffer[i],
				                      &rx_buffer[i],
									  timeout);
		/* Abort if transfer fails */
		if (status != SPI_STATUS_OK)
		{
			return status;
		}


		if ((i + 1U) < length)
		{
		    for (volatile uint32_t gap = 0U; gap < 500U; gap++)
		    {
		        __NOP();
		    }
	    }
	}

	return SPI_STATUS_OK;

}
