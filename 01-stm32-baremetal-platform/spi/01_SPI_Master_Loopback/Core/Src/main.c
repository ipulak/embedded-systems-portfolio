#include "main.h"
#include "spi_driver.h"

/* Watch these variables in STM32CubeIDE while debugging. */
volatile uint8_t spi_tx_byte = 0x96U;
volatile uint8_t spi_rx_byte = 0x00U;
volatile spi_status_t spi_last_status = SPI_STATUS_NOT_IMPLEMENTED;
volatile uint32_t spi_loopback_pass_count = 0U;
volatile uint32_t spi_loopback_fail_count = 0U;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();

    /* Day 01 starts with Mode 0: CPOL = 0, CPHA = 0. */
    spi2_init(SPI_MODE_3);

    while (1)
    {
        uint8_t received = 0U;

        spi_last_status = spi2_transfer_byte(spi_tx_byte,
                                             &received,
                                             100000U);
        spi_rx_byte = received;

        if ((spi_last_status == SPI_STATUS_OK) &&
            (spi_rx_byte == spi_tx_byte))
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
