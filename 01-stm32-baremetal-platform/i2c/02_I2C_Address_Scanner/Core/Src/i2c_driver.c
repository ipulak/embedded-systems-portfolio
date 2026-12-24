/*
 * i2c_driver.c
 *
 *  Created on: 23-Dec-2026
 *      Author: pulak_mac
 */

#include "i2c_driver.h"

void I2C_GPIO_Init(void)
{
    /* Enable clock for GPIOB */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    (void)RCC->AHB1ENR;

    /* Select PB8 AND PB9 Mode as alternate function mode */
    GPIOB->MODER &= ~(0xFU << 16);
    GPIOB->MODER |= ((1U << 17) | (1U << 19));

    /* Select AF4 as alternative mode for PB8 and PB9 */
    GPIOB->AFR[1] &= ~((0xFU << 0) | (0xFU << 4));
    GPIOB->AFR[1] |=  ((4U << 0) | (4U << 4));

    /* Configure open-drain */
    GPIOB->OTYPER |= (1U << 8) | (1U << 9);

    /* Configure medium speed */
    GPIOB->OSPEEDR &= ~((3U << 16) | (3U << 18));
    GPIOB->OSPEEDR |=  ((1U << 16) | (1U << 18));

    /* Disable internal pull-up/down */
    GPIOB->PUPDR &= ~((3U << 16) | (3U << 18));

}

void I2C_Init(void)
{
    /* Enable I2C1 peripheral clock */
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    (void)RCC->APB1ENR;

    /* Reset I2C peripheral */
    RCC->APB1RSTR |= RCC_APB1RSTR_I2C1RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST;

    /* Disable peripheral before configuration */
    I2C1->CR1 &= ~I2C_CR1_PE;

    /* APB1 clock = 42 MHz */
    I2C1->CR2 = 42U;

    /* Standard mode: SCL = 100 kHz */
    I2C1->CCR = 210U;

    /* Maximum rise time */
    I2C1->TRISE = 43U;

    /* Enable I2C peripheral */
    I2C1->CR1 |= I2C_CR1_PE;
}

int I2C_ProbeAddress(uint8_t address)
{
    uint32_t timeout = 100000U;

    // 1. Check if bus is busy
    /* Wait for previous transaction to finish */
    while ((I2C1->SR2 & I2C_SR2_BUSY) ||
           (I2C1->CR1 & I2C_CR1_STOP))
    {
        if (--timeout == 0U)
            return -2;
    }

    /* Reset timeout for START generation */
    timeout = 100000U;

    // 2. Generate START
    I2C1->CR1 |= I2C_CR1_START;

    // 3. Wait for START condition
    while (!(I2C1->SR1 & I2C_SR1_SB))
    {
        if (--timeout == 0U)
            return -1;
    }

    // 4. Transmit address (write mode)
    I2C1->DR = (address << 1);

    timeout = 100000U;

    // 5. Wait for ACK or NACK
    while (!(I2C1->SR1 &
           (I2C_SR1_ADDR | I2C_SR1_AF)))
    {
        if (--timeout == 0U)
        {
            if (I2C1->SR2 & I2C_SR2_MSL)
                I2C1->CR1 |= I2C_CR1_STOP;

            return -1;
        }
    }

    // 6. Handle NACK
    if (I2C1->SR1 & I2C_SR1_AF)
    {
        I2C1->CR1 |= I2C_CR1_STOP;
        I2C1->SR1 &= ~I2C_SR1_AF;

        return 0;
    }

    // 7. Clear ADDR after ACK
    (void)I2C1->SR1;
    (void)I2C1->SR2;

    // 8. Generate STOP
    I2C1->CR1 |= I2C_CR1_STOP;

    return 1;
}
