/*
 * spi_driver.c
 *
 *  Created on: 21-Dec-2026
 *      Author: pulak_mac
 */

#include "spi_driver.h"

#define    SPI_BUFFER_LENGTH    4U
volatile uint8_t spi_rx_byte = 0U;
volatile uint32_t spi_rx_count = 0U;

static const uint8_t slave_tx_buffer[SPI_BUFFER_LENGTH] =
{
		0xA1, 0xB2, 0xC3, 0xD4
};

volatile uint8_t slave_rx_buffer[SPI_BUFFER_LENGTH];

static uint32_t spi_index = 0U;

void spi2_slave_init(void)
{
	/* Enable GPIOB and SPI2 clocks */
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
	RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;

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
	SPI2->CR2 |= SPI_CR2_RXNEIE;

	/* Enable SPI2 */
	SPI2->CR1 |= SPI_CR1_SPE;

	/* Pre-load first transmit byte */
	if ((SPI2-> SR & SPI_SR_TXE) != 0U)
	{
		*(__IO uint8_t *)&SPI2->DR = slave_tx_buffer[0];
	}
	/* Enable SPI@ interrupt in NVIC */
	NVIC->ISER[1] = (1U << 4);

}

uint8_t spi2_slave_transfer_byte(uint8_t tx_data)
{

	uint8_t rx_data;

	/* wait until transmit buffer is empty */
	while ((SPI2->SR & SPI_SR_TXE) == 0U)
	{
      /* Wait */
	}

	/* Prepare data for master */
	*(__IO uint8_t *)&SPI2->DR = tx_data;

	/* Wait until data arrives from master */
	while ((SPI2->SR & SPI_SR_RXNE) == 0U)
	{
		/* Wait */
	}

	/* Read received data */
	rx_data = *(__IO uint8_t *)&SPI2->DR;

	return rx_data;
}

bool spi2_slave_transfer_buffer(
    const uint8_t *tx_buffer,
    uint8_t *rx_buffer,
    uint32_t length)
{
	/* validate all input parameters */
	if ((tx_buffer == 0) ||
		(rx_buffer == 0) ||
		(length == 0U))
	{
		return false;
	}

	/* Exchange byte with master */
	for (uint32_t i = 0U; i < length; i++)
	{
		rx_buffer[i] = spi2_slave_transfer_byte(tx_buffer[i]);
	}
	return true;
}

void SPI2_IRQHandler(void)
{
	/* check whether RXNE is set */
	if ((SPI2->SR & SPI_SR_RXNE) != 0U)
	{

		/* Read received data from SPI2->DR */
		slave_rx_buffer[spi_index] = *(__IO uint8_t *)&SPI2->DR;

		/* Increment spi_rx_count and spi_index */
		spi_rx_count++;
		spi_index ++;

		/* Reset spi index if buffer length is reached */
		if (spi_index >= SPI_BUFFER_LENGTH)
		{
			spi_index = 0U;
		}
		/* Check TXE and pre-load next byte */
		if ((SPI2->SR & SPI_SR_TXE) != 0U)
		{
			*(__IO uint8_t *)&SPI2->DR = slave_tx_buffer[spi_index];
		}


	}

}

