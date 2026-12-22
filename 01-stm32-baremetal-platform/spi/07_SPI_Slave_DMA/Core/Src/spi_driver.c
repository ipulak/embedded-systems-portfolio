/*
 * spi_driver.c
 *
 *  Created on: 21-Dec-2026
 *      Author: pulak_mac
 */

#include "spi_driver.h"

void spi2_slave_init(void)
{
	/* Enable GPIOB, SPI2, DMA clocks */
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
	RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
	RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;

	/* Configure PB12-PB15 in alternative function mode */
	GPIOB->MODER &= ~(0xFFU << 24);
	GPIOB->MODER |= ((1U << 25) | (1U << 27) | (1U << 29) | (1U << 31));

	/* Select AF5 for PB12-PB15 */
	GPIOB->AFR[1] &= ~(0xFFFFU << 16);
	GPIOB->AFR[1] |= 0X55550000U;

	/* Configure OTYPER, OSPEEDR and PUPDR */
	GPIOB->OTYPER &= ~(0x0FU << 12);
	GPIOB->OSPEEDR &= ~(0xFFU <<24);
	GPIOB->OSPEEDR |= ((1U << 25) | (1U << 27)
					  | (1U << 29) | (1U <<31));
	GPIOB->PUPDR &= ~(0xFFU << 24);
	GPIOB->PUPDR |= (1U << 24);

	/*===============SPI Configuration ===================*/
			/* Making SPI Disable
			 * Select slave
			 * Select SSM
			 * Select clock polarity
			 * Select clock phase
			 * Select Data Frame format
			 * Select MSB 1st data transfer
			 * Select full-duplex
			 * Select two-line communication
			 * Select CRC disabled */

	SPI2->CR1 &= ~SPI_CR1_SPE;
	SPI2->CR1 &= ~SPI_CR1_MSTR;
	SPI2->CR1 &= ~SPI_CR1_SSM;
	SPI2->CR1 &= ~SPI_CR1_CPOL;
	SPI2->CR1 &= ~SPI_CR1_CPHA;
	SPI2->CR1 &= ~SPI_CR1_DFF;
	SPI2->CR1 &= ~SPI_CR1_LSBFIRST;
	SPI2->CR1 &= ~SPI_CR1_RXONLY;
	SPI2->CR1 &= ~SPI_CR1_BIDIMODE;
	SPI2->CR1 &= ~SPI_CR1_CRCEN;

	/* Setting polling, we don't need interrupt or DMA */
	SPI2->CR2 = 0U;

	/* Enable SPI2 */
	SPI2->CR1 |= SPI_CR1_SPE;

}

void spi2_dma_init(void)
{
    /* Disable DMA1 Stream 3 */
	DMA1_Stream3->CR &= ~DMA_SxCR_EN;

    /* Disable DMA1 Stream 4 */
	DMA1_Stream4->CR &= ~DMA_SxCR_EN;

    /* Confirm both streams are disabled */
	while ((DMA1_Stream3->CR & DMA_SxCR_EN) != 0U)
	{
		/* Wait */
	}

	while ((DMA1_Stream4->CR & DMA_SxCR_EN) != 0U)
	{
		/* Wait */
	}

    /* Configure both streams */
	DMA1_Stream3->CR = DMA_SxCR_MINC |
	                   DMA_SxCR_PL_1;

	DMA1_Stream4->CR = DMA_SxCR_MINC |
	                   DMA_SxCR_DIR_0 |
	                   DMA_SxCR_PL_0;

	/* RX Peripheral address */
	DMA1_Stream3->PAR = (uint32_t)&SPI2->DR;

	/* TX Peripheral address */
	DMA1_Stream4->PAR = (uint32_t)&SPI2->DR;

	/* Select direct mode instead of FIFO */
	DMA1_Stream3->FCR = 0U;
	DMA1_Stream4->FCR = 0U;

	DMA1_Stream3->NDTR = 4U; /* receive 4 byte */
	DMA1_Stream4->NDTR = 4U; /* Transmit 4 byte */
}

bool spi2_slave_dma_transfer(
    const uint8_t *tx_buffer,
    uint8_t *rx_buffer,
    uint32_t length)
{
    /* Validate parameters */
    if ((tx_buffer == 0) ||
        (rx_buffer == 0) ||
        (length == 0U) ||
        (length > 65535U))
    {
        return false;
    }

    /* Wait until slave is deselected (NSS HIGH) */
    while ((GPIOB->IDR & (1U << 12)) == 0U)
    {
    }

    /* Confirm DMA streams are disabled */
    if (((DMA1_Stream3->CR |
          DMA1_Stream4->CR) & DMA_SxCR_EN) != 0U)
    {
        return false;
    }

    /* Clear RX DMA flags */
    DMA1->LIFCR = DMA_LIFCR_CTCIF3  |
                  DMA_LIFCR_CHTIF3  |
                  DMA_LIFCR_CTEIF3  |
                  DMA_LIFCR_CDMEIF3 |
                  DMA_LIFCR_CFEIF3;

    /* Clear TX DMA flags */
    DMA1->HIFCR = DMA_HIFCR_CTCIF4  |
                  DMA_HIFCR_CHTIF4  |
                  DMA_HIFCR_CTEIF4  |
                  DMA_HIFCR_CDMEIF4 |
                  DMA_HIFCR_CFEIF4;

    /* Configure buffer addresses */
    DMA1_Stream3->M0AR = (uint32_t)rx_buffer;
    DMA1_Stream4->M0AR = (uint32_t)tx_buffer;

    /* Configure transfer lengths */
    DMA1_Stream3->NDTR = length;
    DMA1_Stream4->NDTR = length;

    /* Prepare RX */
    DMA1_Stream3->CR |= DMA_SxCR_EN;
    SPI2->CR2 |= SPI_CR2_RXDMAEN;

    /* Prepare TX */
    DMA1_Stream4->CR |= DMA_SxCR_EN;
    SPI2->CR2 |= SPI_CR2_TXDMAEN;

    bool passed = true;

    /* Wait for master to complete transaction */
    while (1)
    {
        /* Check errors */
        if ((DMA1->LISR & (DMA_LISR_TEIF3 |
                           DMA_LISR_DMEIF3 |
                           DMA_LISR_FEIF3)) != 0U ||
            (DMA1->HISR & (DMA_HISR_TEIF4 |
                           DMA_HISR_DMEIF4 |
                           DMA_HISR_FEIF4)) != 0U ||
            (SPI2->SR & SPI_SR_OVR) != 0U)
        {
            passed = false;
            break;
        }

        /* Check DMA completion */
        if (((DMA1->LISR & DMA_LISR_TCIF3) != 0U) &&
            ((DMA1->HISR & DMA_HISR_TCIF4) != 0U))
        {
            break;
        }
    }

    /* Wait until master deselects slave */
    while ((GPIOB->IDR & (1U << 12)) == 0U)
    {
    }

    /* Disable DMA requests */
    SPI2->CR2 &= ~(SPI_CR2_RXDMAEN |
                   SPI_CR2_TXDMAEN);

    /* Disable DMA streams */
    DMA1_Stream3->CR &= ~DMA_SxCR_EN;
    DMA1_Stream4->CR &= ~DMA_SxCR_EN;

    while (((DMA1_Stream3->CR |
             DMA1_Stream4->CR) & DMA_SxCR_EN) != 0U)
    {
    }

    /* Clear unexpected data / overrun */
    if ((SPI2->SR & (SPI_SR_RXNE | SPI_SR_OVR)) != 0U)
    {
        (void)SPI2->DR;
        (void)SPI2->SR;
        passed = false;
    }

    return passed;
}
