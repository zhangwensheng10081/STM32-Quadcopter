/* 配置 144 MHz 系统时钟、任务调度、中断和故障停机。 */
#include "App_freeRTOS_Task.h"
#include "gpio.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"

static void clock_init(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM = 16;
    osc.PLL.PLLN = 288;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = 6;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();
    clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_4) != HAL_OK) Error_Handler();
    if (SystemCoreClock != configCPU_CLOCK_HZ) Error_Handler();
}

int main(void)
{
    HAL_Init();
    MX_GPIO_Init();
    clock_init();
    MX_USART2_UART_Init();
    MX_SPI1_Init();
    MX_I2C1_Init();
    MX_I2C2_Init();
    MX_TIM1_Init();
    MX_TIM2_Init();
    MX_TIM3_Init();
    MX_TIM4_Init();
    App_freeRTOS_start();
    Error_Handler();
    return 0;
}

extern void xPortSysTickHandler(void);
void SysTick_Handler(void)
{
    HAL_IncTick();
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) xPortSysTickHandler();
}

void Error_Handler(void)
{
    __disable_irq();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIOA->BSRR = (GPIO_PIN_1 | GPIO_PIN_10) << 16;
    GPIOB->BSRR = (uint32_t)(GPIO_PIN_4 | GPIO_PIN_9 | LED3_Pin | LED4_Pin) << 16;
    GPIOA->MODER = (GPIOA->MODER & ~((3U<<2)|(3U<<20))) | (1U<<2)|(1U<<20);
    GPIOB->MODER = (GPIOB->MODER & ~((3U<<8)|(3U<<18))) | (1U<<8)|(1U<<18);
    for (;;) {}
}
void HardFault_Handler(void) { Error_Handler(); }
void NMI_Handler(void) { Error_Handler(); }
void BusFault_Handler(void) { Error_Handler(); }
void MemManage_Handler(void) { Error_Handler(); }
void UsageFault_Handler(void) { Error_Handler(); }
void vApplicationMallocFailedHook(void) { Error_Handler(); }
void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name;
    Error_Handler();
}
