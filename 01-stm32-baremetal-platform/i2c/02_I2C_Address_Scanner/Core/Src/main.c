#include "main.h"
#include "i2c_driver.h"

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
#define I2C_SCAN_FIRST  0x08U
#define I2C_SCAN_LAST   0x77U
#define I2C_SCAN_SIZE   112U

volatile int scan_results[I2C_SCAN_SIZE];

volatile uint8_t found_addresses[I2C_SCAN_SIZE];

volatile uint32_t scan_count = 0;
volatile uint32_t device_count = 0;
volatile uint32_t nack_count = 0;
volatile uint32_t error_count = 0;

volatile uint8_t scan_finished = 0;

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();

    I2C_GPIO_Init();
    I2C_Init();

    for (uint8_t addr = I2C_SCAN_FIRST;
         addr <= I2C_SCAN_LAST;
         addr++)
    {
        int result = I2C_ProbeAddress(addr);

        scan_results[scan_count] = result;
        scan_count++;

        if (result == 1)
        {
            /* Device detected */
            found_addresses[device_count] = addr;
            device_count++;
        }
        else if (result == 0)
        {
            /* No device at this address */
            nack_count++;
        }
        else
        {
            /* Timeout or bus error */
            error_count++;
            break;
        }
    }

    scan_finished = 1;

    while (1)
    {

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
