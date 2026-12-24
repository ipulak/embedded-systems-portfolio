/*
 * i2c_driver.c
 *
 *  Created on: 23-Dec-2026
 *      Author: pulak_mac
 */

#include "i2c_driver.h"

volatile uint32_t slave_addr_count = 0;
volatile uint32_t slave_stop_count = 0;
volatile uint32_t slave_rx_count = 0;
volatile uint8_t slave_rx_data = 0;
volatile uint8_t slave_rx_buffer[I2C_RX_BUFFER_SIZE] = {0};
volatile uint32_t slave_tx_count = 0;
volatile uint32_t slave_nack_count = 0;

static uint8_t slave_tx_active = 0;
volatile uint8_t slave_register_map[I2C_REGISTER_COUNT] =
{
    0xA5,   /* WHO_AM_I */
    0x01,   /* STATUS   */
    0x25,   /* TEMP_DATA */
    0x10    /* CONFIG */
};

volatile uint8_t slave_selected_register = 0xFF;
volatile uint8_t slave_last_tx_data = 0;
void I2C_Slave_GPIO_Init(void)
{
    /* Enable GPIOB clock */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    (void)RCC->AHB1ENR;

    /* PB8 = SCL, PB7 = SDA */

    /* Open-drain */
    GPIOB->OTYPER |= (1U << 7) | (1U << 8);

    /* High speed */
    GPIOB->OSPEEDR &= ~((3U << 14) | (3U << 16));
    GPIOB->OSPEEDR |=  ((2U << 14) | (2U << 16));

    /* No internal pull-up: external resistors used */
    GPIOB->PUPDR &= ~((3U << 14) | (3U << 16));

    /* PB7: AF4 */
    GPIOB->AFR[0] &= ~(0xFU << 28);
    GPIOB->AFR[0] |=  (4U << 28);

    /* PB8: AF4 */
    GPIOB->AFR[1] &= ~(0xFU << 0);
    GPIOB->AFR[1] |=  (4U << 0);

    /* Alternate function mode */
    GPIOB->MODER &= ~((3U << 14) | (3U << 16));
    GPIOB->MODER |=  ((2U << 14) | (2U << 16));
}

int I2C_Slave_Init(uint8_t address)
{
    uint32_t ppre1;
    uint32_t pclk1;
    uint32_t freq_mhz;

    /* Determine actual APB1 clock */
    ppre1 = (RCC->CFGR >> 10) & 0x7U;

    pclk1 = SystemCoreClock;

    if (ppre1 >= 4U)
        pclk1 >>= (ppre1 - 3U);

    freq_mhz = pclk1 / 1000000U;

    if ((freq_mhz < 2U) || (freq_mhz > 42U))
        return -1;

    /* Enable I2C1 clock */
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    (void)RCC->APB1ENR;

    /* Reset I2C peripheral */
    RCC->APB1RSTR |= RCC_APB1RSTR_I2C1RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST;

    /* Disable peripheral before configuration */
    I2C1->CR1 = 0U;

    /* Configure peripheral clock frequency */
    I2C1->CR2 = freq_mhz;

    /* Configure 7-bit own slave address */
    I2C1->OAR1 = (1U << 14) |
                 ((uint32_t)(address & 0x7FU) << 1);

    /* Enable peripheral */
    I2C1->CR1 |= I2C_CR1_PE;

    /* Enable acknowledgement */
    I2C1->CR1 |= I2C_CR1_ACK;

    return 0;
}

void I2C_Slave_Poll(void)
{
    /* 1. Handle NACK from master */
    if (I2C1->SR1 & I2C_SR1_AF)
    {
        I2C1->SR1 &= ~I2C_SR1_AF;

        slave_nack_count++;
        slave_tx_active = 0;
    }

    /* 2. Receive register address */
    if (I2C1->SR1 & I2C_SR1_RXNE)
    {
        slave_rx_data = (uint8_t)I2C1->DR;

        /* First received byte is register address */
        if (slave_rx_count == 0)
        {
            slave_selected_register = slave_rx_data;
        }

        if (slave_rx_count < I2C_RX_BUFFER_SIZE)
        {
            slave_rx_buffer[slave_rx_count] = slave_rx_data;
        }

        slave_rx_count++;
    }

    /* 3. Address matched */
    if (I2C1->SR1 & I2C_SR1_ADDR)
    {
        /* Clear ADDR and check direction */
        (void)I2C1->SR1;
        uint32_t sr2 = I2C1->SR2;

        slave_addr_count++;

        if (sr2 & I2C_SR2_TRA)
        {
            /* Master requests READ */
            slave_tx_active = 1;
            slave_tx_count = 0;
        }
        else
        {
            /* Master requests WRITE */
            slave_tx_active = 0;
            slave_rx_count = 0;
        }
    }

    /* 4. Transmit selected register value */
    if (slave_tx_active &&
        slave_tx_count == 0 &&
        (I2C1->SR1 & I2C_SR1_TXE))
    {
        if (slave_selected_register < I2C_REGISTER_COUNT)
        {
            slave_last_tx_data =
                slave_register_map[slave_selected_register];
        }
        else
        {
            /* Invalid register address */
            slave_last_tx_data = 0xFF;
        }

        I2C1->DR = slave_last_tx_data;

        slave_tx_count++;
    }

    /* 5. STOP detected */
    if (I2C1->SR1 & I2C_SR1_STOPF)
    {
        (void)I2C1->SR1;
        I2C1->CR1 |= I2C_CR1_ACK;

        slave_tx_active = 0;
        slave_stop_count++;
    }
}
