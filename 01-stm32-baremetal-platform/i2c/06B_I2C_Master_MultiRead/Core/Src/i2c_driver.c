/*
 * i2c_driver.c
 *
 *  Created on: 23-Dec-2026
 *      Author: pulak_mac
 */

#include "i2c_driver.h"
#include <stddef.h>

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

static int I2C_WaitEvent(uint32_t flag)
{
    uint32_t timeout = 100000U;

    while (timeout--)
    {
        uint32_t sr1 = I2C1->SR1;

        if (sr1 & (I2C_SR1_BERR |
                   I2C_SR1_ARLO |
                   I2C_SR1_OVR))
        {
            return -4;
        }

        if (sr1 & I2C_SR1_AF)
        {
            return 0;
        }

        if (sr1 & flag)
        {
            return 1;
        }
    }

    return -1;
}

static int I2C_WaitIdle(void)
{
    uint32_t timeout = 100000U;

    while ((I2C1->SR2 & I2C_SR2_BUSY) ||
           (I2C1->CR1 & I2C_CR1_STOP))
    {
        if (--timeout == 0U)
        {
            return -2;
        }
    }

    return 1;
}

int I2C_MasterReadByte(uint8_t address,
                       uint8_t *data)
{
    int result;
    uint32_t primask;

    /* 1. Validate parameters */
    if (data == NULL || address > 0x7F)
        return -5;

    /* 2. Wait for bus idle */
    result = I2C_WaitIdle();

    if (result != 1)
        return result;

    /* 3. Disable POS */
    I2C1->CR1 &= ~I2C_CR1_POS;

    /* 4. Generate START */
    I2C1->CR1 |= I2C_CR1_START;

    result = I2C_WaitEvent(I2C_SR1_SB);

    if (result != 1)
        goto error;

    /* 5. Send slave address in read mode */
    I2C1->DR = (address << 1) | 1U;

    /* 6. Wait for address acknowledgement */
    result = I2C_WaitEvent(I2C_SR1_ADDR);

    if (result != 1)
        goto error;

    /* 7. Disable ACK for single-byte reception */
    I2C1->CR1 &= ~I2C_CR1_ACK;

    /* 8. Protect the timing-sensitive sequence */
    primask = __get_PRIMASK();
    __disable_irq();

    /* Clear ADDR */
    (void)I2C1->SR1;
    (void)I2C1->SR2;

    /* Request STOP */
    I2C1->CR1 |= I2C_CR1_STOP;

    __set_PRIMASK(primask);

    /* 9. Wait until received data is available */
    result = I2C_WaitEvent(I2C_SR1_RXNE);

    if (result != 1)
        goto error;

    /* 10. Read received byte */
    *data = (uint8_t)I2C1->DR;

    return I2C_WaitIdle();

error:

    if (I2C1->SR2 & I2C_SR2_MSL)
    {
        I2C1->CR1 |= I2C_CR1_STOP;
    }

    I2C1->SR1 &= ~(I2C_SR1_AF   |
                   I2C_SR1_BERR |
                   I2C_SR1_ARLO |
                   I2C_SR1_OVR);

    return result;
}
int I2C_MasterRead(uint8_t address,
                   uint8_t *buffer,
                   uint32_t length)
{
    int result;
    uint32_t primask;

    /* 1. Validate parameters */
    if (buffer == NULL || length == 0 || address > 0x7F)
        return -5;

    /* 2. Reuse single-byte implementation */
    if (length == 1)
        return I2C_MasterReadByte(address, buffer);

    /* 3. Wait for bus idle */
    result = I2C_WaitIdle();

    if (result != 1)
        return result;

    /* 4. Configure ACK and POS */
    I2C1->CR1 |= I2C_CR1_ACK;
    I2C1->CR1 &= ~I2C_CR1_POS;

    /* 5. Generate START */
    I2C1->CR1 |= I2C_CR1_START;

    result = I2C_WaitEvent(I2C_SR1_SB);

    if (result != 1)
        goto error;

    /* 6. Send address in read mode */
    I2C1->DR = (address << 1) | 1U;

    result = I2C_WaitEvent(I2C_SR1_ADDR);

    if (result != 1)
        goto error;

    /* 7. Special case: exactly two bytes */
    if (length == 2)
    {
        I2C1->CR1 |= I2C_CR1_POS;
        I2C1->CR1 &= ~I2C_CR1_ACK;

        /* Clear ADDR */
        (void)I2C1->SR1;
        (void)I2C1->SR2;

        result = I2C_WaitEvent(I2C_SR1_BTF);

        if (result != 1)
            goto error;

        primask = __get_PRIMASK();
        __disable_irq();

        I2C1->CR1 |= I2C_CR1_STOP;

        buffer[0] = (uint8_t)I2C1->DR;
        buffer[1] = (uint8_t)I2C1->DR;

        __set_PRIMASK(primask);
    }
    else
    {
        /* 8. Three or more bytes */

        /* Clear ADDR */
        (void)I2C1->SR1;
        (void)I2C1->SR2;

        /* Receive until three bytes remain */
        while (length > 3)
        {
            result = I2C_WaitEvent(I2C_SR1_RXNE);

            if (result != 1)
                goto error;

            *buffer++ = (uint8_t)I2C1->DR;

            length--;
        }

        /* 9. Handle the final three bytes */
        result = I2C_WaitEvent(I2C_SR1_BTF);

        if (result != 1)
            goto error;

        /* Disable ACK */
        I2C1->CR1 &= ~I2C_CR1_ACK;

        /* Read the third-last byte */
        *buffer++ = (uint8_t)I2C1->DR;

        result = I2C_WaitEvent(I2C_SR1_BTF);

        if (result != 1)
            goto error;

        /* 10. Receive final two bytes */
        primask = __get_PRIMASK();
        __disable_irq();

        I2C1->CR1 |= I2C_CR1_STOP;

        *buffer++ = (uint8_t)I2C1->DR;
        *buffer = (uint8_t)I2C1->DR;

        __set_PRIMASK(primask);
    }

    result = I2C_WaitIdle();

    /* Restore default configuration */
    I2C1->CR1 &= ~I2C_CR1_POS;
    I2C1->CR1 |= I2C_CR1_ACK;

    return result;

error:

    if (I2C1->SR2 & I2C_SR2_MSL)
    {
        I2C1->CR1 |= I2C_CR1_STOP;
    }

    I2C1->SR1 &= ~(I2C_SR1_AF   |
                   I2C_SR1_BERR |
                   I2C_SR1_ARLO |
                   I2C_SR1_OVR);

    I2C1->CR1 &= ~I2C_CR1_POS;
    I2C1->CR1 &= ~I2C_CR1_ACK;

    return result;
}
