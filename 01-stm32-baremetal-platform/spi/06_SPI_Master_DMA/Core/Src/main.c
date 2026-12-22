#include "main.h"
#include "spi_driver.h"


#define   EXPECTED_SLAVE_RESPONSE   0x3CU

/* Watch these variables in STM32CubeIDE while debugging. */
#define SPI_TEST_LENGTH 4U

const uint8_t spi_tx_buffer[SPI_TEST_LENGTH] =
{
    0x11, 0x22, 0x33, 0x44
};

uint8_t spi_rx_buffer[SPI_TEST_LENGTH] = {0};

const uint8_t expected_slave_data[SPI_TEST_LENGTH] =
{
	0xA1, 0xB2, 0xC3, 0xD4
};
volatile spi_status_t spi_last_status = SPI_STATUS_NOT_IMPLEMENTED;
volatile uint32_t spi_loopback_pass_count = 0U;
volatile uint32_t spi_loopback_fail_count = 0U;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
extern volatile uint32_t spi_test_force_timeout;

extern volatile uint32_t spi_test_force_dma_error;

volatile spi_status_t test_results[7];

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();

    /* Day 01 starts with Mode 0: CPOL = 0, CPHA = 0. */
    spi2_init(SPI_MODE_0);
    spi2_dma_init();


    /* TC01: NULL TX buffer */
    test_results[0] = spi2_dma_transfer(
        NULL, spi_rx_buffer, 4U, 100000U);

    /* TC02: NULL RX buffer */
    test_results[1] = spi2_dma_transfer(
        spi_tx_buffer, NULL, 4U, 100000U);

    /* TC03: Zero length */
    test_results[2] = spi2_dma_transfer(
        spi_tx_buffer, spi_rx_buffer, 0U, 100000U);

    /* TC04: Length exceeds DMA limit */
    test_results[3] = spi2_dma_transfer(
        spi_tx_buffer, spi_rx_buffer, 65536U, 100000U);
    /* TC05: DMA already busy */

    /* Keep SPI DMA requests disabled */
    SPI2->CR2 &= ~(SPI_CR2_RXDMAEN |
                   SPI_CR2_TXDMAEN);

    /* Prepare RX stream with a valid buffer */
    DMA1_Stream3->M0AR = (uint32_t)spi_rx_buffer;
    DMA1_Stream3->NDTR = SPI_TEST_LENGTH;

    /* Simulate busy condition */
    DMA1_Stream3->CR |= DMA_SxCR_EN;

    test_results[4] = spi2_dma_transfer(
        spi_tx_buffer,
        spi_rx_buffer,
        SPI_TEST_LENGTH,
        100000U);

    /* Restore hardware state */
    DMA1_Stream3->CR &= ~DMA_SxCR_EN;

    while ((DMA1_Stream3->CR & DMA_SxCR_EN) != 0U)
    {
    }
    /* TC06: Force DMA timeout */

    spi_test_force_timeout = 1U;

    test_results[5] = spi2_dma_transfer(
        spi_tx_buffer,
        spi_rx_buffer,
        SPI_TEST_LENGTH,
        100000U);

    spi_test_force_timeout = 0U;

    /* TC07: Simulate DMA error */

    /* Prevent actual SPI transmission */
    spi_test_force_timeout = 1U;
    spi_test_force_dma_error = 1U;

    test_results[6] = spi2_dma_transfer(
        spi_tx_buffer,
        spi_rx_buffer,
        SPI_TEST_LENGTH,
        100000U);

    spi_test_force_dma_error = 0U;
    spi_test_force_timeout = 0U;
    while (1)
    {
        spi2_cs_assert();

        spi_last_status = spi2_dma_transfer(
                              spi_tx_buffer,
                              spi_rx_buffer,
                              SPI_TEST_LENGTH,
                              100000U);

        spi2_cs_deassert();

        bool passed = (spi_last_status == SPI_STATUS_OK);

        for (uint32_t i = 0U; i < SPI_TEST_LENGTH; i++)
        {
            if (spi_rx_buffer[i] != expected_slave_data[i])
            {
                passed = false;
                break;
            }
        }

        if (passed)
        {
            spi_loopback_pass_count++;
            HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
        }
        else
        {
            spi_loopback_fail_count++;
        }

        HAL_Delay(100U);
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef oscillator = {0};
    RCC_ClkInitTypeDef clocks = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

    oscillator.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    oscillator.HSIState = RCC_HSI_ON;
    oscillator.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    oscillator.PLL.PLLState = RCC_PLL_ON;
    oscillator.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    oscillator.PLL.PLLM = 16U;
    oscillator.PLL.PLLN = 336U;
    oscillator.PLL.PLLP = RCC_PLLP_DIV4;
    oscillator.PLL.PLLQ = 2U;
    oscillator.PLL.PLLR = 2U;

    if (HAL_RCC_OscConfig(&oscillator) != HAL_OK)
    {
        Error_Handler();
    }

    clocks.ClockType = RCC_CLOCKTYPE_HCLK |
                       RCC_CLOCKTYPE_SYSCLK |
                       RCC_CLOCKTYPE_PCLK1 |
                       RCC_CLOCKTYPE_PCLK2;
    clocks.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clocks.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clocks.APB1CLKDivider = RCC_HCLK_DIV2;
    clocks.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&clocks, FLASH_LATENCY_2) != HAL_OK)
    {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

    gpio.Pin = LD2_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LD2_GPIO_Port, &gpio);
}

void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}
