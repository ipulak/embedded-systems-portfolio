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

static const uint8_t *spi_tx_ptr;
static uint8_t *spi_rx_ptr;

static uint32_t spi_length;
static volatile uint32_t spi_index;

static volatile bool spi_busy = false;
static volatile bool spi_byte_received = false;
#define SPI_INTER_BYTE_GAP_MS 2U

static bool spi_gap_started = false;
static uint32_t spi_gap_start_ms = 0U;

/* Initialize SPI */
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

    /* Enabling RXNE interrupt */
    SPI2->CR2 |= SPI_CR2_RXNEIE;

    /* Enable SPI2 by setting SPE only after configuration. */
    SPI2->CR1 |= SPI_CR1_SPE;

    /* Enable interrupt through NVIC */
    NVIC_EnableIRQ(SPI2_IRQn);
}

/* Select Slave */
void spi2_cs_assert(void)
{
	/* Making PB12 as low */
	GPIOB->BSRR = (1U << (12U + 16U));
}

/* De-Select Slave */
void spi2_cs_deassert(void)
{
	/* Making PB12 as high */
	GPIOB->BSRR = (1U << 12);
}

/* Start non-blocking transfer */
spi_status_t spi2_transfer_start(
    const uint8_t *tx_buffer,
    uint8_t *rx_buffer,
    uint32_t length)
{
	/* Validate parameters */
	if ((tx_buffer == 0) ||
		(rx_buffer == 0) ||
		(length == 0U))
	{
		return SPI_STATUS_BAD_ARGUMENT;
	}

	/* Check software busy state */
	if (spi_busy)
	{
	    return SPI_STATUS_BUSY;
	}

	/* Check hardware readiness */
	if (((SPI2->SR & SPI_SR_TXE) == 0) ||
		((SPI2->SR & SPI_SR_BSY) != 0))
	{
		return SPI_STATUS_BUSY;
	}

	/* Save the transfer context */
	spi_tx_ptr = tx_buffer;
	spi_rx_ptr = rx_buffer;
	spi_length = length;
	spi_byte_received = false;
	spi_index = 0U;
	spi_gap_started = false;

	/* Mark transaction as active */
	spi_busy = true;

	/* Select Slave */
	spi2_cs_assert();

	/* Initiate first byte transfer */
	*(__IO uint8_t *)&SPI2->DR =
			spi_tx_ptr[spi_index];

	/* Return without waiting */
	return SPI_STATUS_OK;
}

/* Handle reception interrupt */
void SPI2_IRQHandler(void)
{
    if ((SPI2->SR & SPI_SR_RXNE) != 0U)
    {
        /* Read received byte */
        uint8_t received =
            *(__IO uint8_t *)&SPI2->DR;

        if (spi_busy && (spi_index < spi_length))
        {
            /* Store received byte */
            spi_rx_ptr[spi_index] = received;

            /* Move to next byte */
            spi_index++;

            /* Notify foreground code */
            spi_byte_received = true;
        }
    }
}

/* Check transaction state */
bool spi2_is_busy(void)
{
    return spi_busy;
}

/* Manage transfer progress */
void spi2_transfer_service(uint32_t now_ms)
{
    /* No transfer or no received-byte notification */
    if (!spi_busy || !spi_byte_received)
    {
        return;
    }

    /* All requested bytes received */
    if (spi_index >= spi_length)
    {
        if (((SPI2->SR & SPI_SR_TXE) != 0U) &&
            ((SPI2->SR & SPI_SR_BSY) == 0U))
        {
            spi2_cs_deassert();
            spi_byte_received = false;
            spi_gap_started = false;
            spi_busy = false;
        }

        return;
    }

    /* Start inter-byte delay */
    if (!spi_gap_started)
    {
        spi_gap_start_ms = now_ms;
        spi_gap_started = true;
        return;
    }

    /* Check elapsed time without blocking */
    if ((uint32_t)(now_ms - spi_gap_start_ms)
        < SPI_INTER_BYTE_GAP_MS)
    {
        return;
    }

    /* Check hardware readiness */
    if (((SPI2->SR & SPI_SR_TXE) != 0U) &&
        ((SPI2->SR & SPI_SR_BSY) == 0U))
    {
        spi_byte_received = false;
        spi_gap_started = false;

        /* Initiate next byte */
        *(__IO uint8_t *)&SPI2->DR =
            spi_tx_ptr[spi_index];
    }
}
