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

volatile uint32_t spi_test_force_timeout = 0U;
volatile uint32_t spi_test_force_dma_error = 0U;

void spi2_init(spi_mode_t mode)
{
    /* Enable GPIOB, SPI2, DMA peripheral clocks. */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;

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



spi_status_t spi2_dma_transfer(
    const uint8_t *tx_buffer,
    uint8_t *rx_buffer,
    uint32_t length,
    uint32_t timeout)
{
    /* Validate parameters */
    if ((tx_buffer == 0) ||
        (rx_buffer == 0) ||
        (length == 0U) ||
        (length > 65535U))
    {
        return SPI_STATUS_BAD_ARGUMENT;
    }

    if ((((DMA1_Stream3->CR |
           DMA1_Stream4->CR) & DMA_SxCR_EN) != 0U) ||
        ((SPI2->SR & SPI_SR_BSY) != 0U) ||
        ((SPI2->SR & SPI_SR_TXE) == 0U))
    {
        return SPI_STATUS_BUSY;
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

    /* Configure memory addresses */
    DMA1_Stream3->M0AR = (uint32_t)rx_buffer;
    DMA1_Stream4->M0AR = (uint32_t)tx_buffer;

    /* Configure transfer length */
    DMA1_Stream3->NDTR = length;
    DMA1_Stream4->NDTR = length;

    /* Prepare RX first */
    DMA1_Stream3->CR |= DMA_SxCR_EN;
    SPI2->CR2 |= SPI_CR2_RXDMAEN;

    /* Start TX */
    DMA1_Stream4->CR |= DMA_SxCR_EN;
    if (spi_test_force_timeout == 0U)
    {
        SPI2->CR2 |= SPI_CR2_TXDMAEN;
    }

    spi_status_t status = SPI_STATUS_OK;
    uint32_t remaining = timeout;

    while (1)
    {
        /* Check RX and TX DMA errors */
    	if ((spi_test_force_dma_error != 0U) ||
    	    ((DMA1->LISR & (DMA_LISR_TEIF3 |
    	                    DMA_LISR_DMEIF3 |
    	                    DMA_LISR_FEIF3)) != 0U) ||
    	    ((DMA1->HISR & (DMA_HISR_TEIF4 |
    	                    DMA_HISR_DMEIF4 |
    	                    DMA_HISR_FEIF4)) != 0U))
    	{
    	    status = SPI_STATUS_DMA_ERROR;
    	    break;
    	}

        /* Check completion of both streams */
        if (((DMA1->LISR & DMA_LISR_TCIF3) != 0U) &&
            ((DMA1->HISR & DMA_HISR_TCIF4) != 0U))
        {
            break;
        }

        /* Check timeout */
        if (remaining == 0U)
        {
            status = SPI_STATUS_TIMEOUT;
            break;
        }

        remaining--;
    }
    /* Disable SPI DMA requests */
    SPI2->CR2 &= ~(SPI_CR2_RXDMAEN |
                   SPI_CR2_TXDMAEN);

    /* Disable DMA streams */
    DMA1_Stream3->CR &= ~DMA_SxCR_EN;
    DMA1_Stream4->CR &= ~DMA_SxCR_EN;

    /* Confirm both streams are disabled */
    while (((DMA1_Stream3->CR |
             DMA1_Stream4->CR) & DMA_SxCR_EN) != 0U)
    {
    }

    /* Wait for physical SPI completion */
    remaining = timeout;

    while (((SPI2->SR & SPI_SR_TXE) == 0U) ||
           ((SPI2->SR & SPI_SR_BSY) != 0U))
    {
        if (remaining == 0U)
        {
            if (status == SPI_STATUS_OK)
            {
                status = SPI_STATUS_TIMEOUT;
            }

            break;
        }

        remaining--;
    }
    /* Drain unexpected received data / clear overrun */
    if ((SPI2->SR & (SPI_SR_RXNE | SPI_SR_OVR)) != 0U)
    {
        (void)SPI2->DR;
        (void)SPI2->SR;

        if (status == SPI_STATUS_OK)
        {
            status = SPI_STATUS_DMA_ERROR;
        }
    }

    return status;
}
