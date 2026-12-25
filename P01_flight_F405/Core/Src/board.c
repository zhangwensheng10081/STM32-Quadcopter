/* 初始化 F405 外设，四路电机 PWM 均为 18 kHz。 */
#include "gpio.h"
#include "tim.h"
#include "spi.h"
#include "i2c.h"
#include "usart.h"

I2C_HandleTypeDef hi2c1, hi2c2;
SPI_HandleTypeDef hspi1;
UART_HandleTypeDef huart2;
TIM_HandleTypeDef htim1, htim2, htim3, htim4;

static void pins(GPIO_TypeDef *port, uint32_t mask, uint32_t mode, uint32_t af)
{
    GPIO_InitTypeDef p = {0};
    p.Pin = mask;
    p.Mode = mode;
    p.Pull = GPIO_NOPULL;
    p.Speed = GPIO_SPEED_FREQ_HIGH;
    p.Alternate = af;
    HAL_GPIO_Init(port, &p);
}

void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOA, SPI1_NSS_Pin | LED1_Pin | LED2_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, NRF_CE_Pin | GPIO_PIN_1 | GPIO_PIN_10, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, LED3_Pin | LED4_Pin | POWER_KEY_Pin | BAT_ADC_EN_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, VX_XSHUT_Pin | GPIO_PIN_4 | GPIO_PIN_9, GPIO_PIN_RESET);
    pins(GPIOA, SPI1_NSS_Pin | LED1_Pin | LED2_Pin | NRF_CE_Pin | GPIO_PIN_1 | GPIO_PIN_10, GPIO_MODE_OUTPUT_PP, 0);
    pins(GPIOB, LED3_Pin | LED4_Pin | BAT_ADC_EN_Pin | VX_XSHUT_Pin | GPIO_PIN_4 | GPIO_PIN_9, GPIO_MODE_OUTPUT_PP, 0);
    pins(GPIOB, POWER_KEY_Pin, GPIO_MODE_OUTPUT_OD, 0);
    pins(GPIOB, GPIO_PIN_1, GPIO_MODE_ANALOG, 0);
}

static void i2c(I2C_HandleTypeDef *h, I2C_TypeDef *instance, uint32_t mask)
{
    pins(GPIOB, mask, GPIO_MODE_AF_OD, GPIO_AF4_I2C1);
    h->Instance = instance;
    h->Init.ClockSpeed = 400000;
    h->Init.DutyCycle = I2C_DUTYCYCLE_2;
    h->Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    if (HAL_I2C_Init(h) != HAL_OK) Error_Handler();
}
void MX_I2C1_Init(void)
{
    __HAL_RCC_I2C1_CLK_ENABLE();
    i2c(&hi2c1, I2C1, GPIO_PIN_6 | GPIO_PIN_7);
}
void MX_I2C2_Init(void)
{
    __HAL_RCC_I2C2_CLK_ENABLE();
    i2c(&hi2c2, I2C2, GPIO_PIN_10 | GPIO_PIN_11);
}
void MX_SPI1_Init(void)
{
    __HAL_RCC_SPI1_CLK_ENABLE();
    pins(GPIOA, GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7, GPIO_MODE_AF_PP, GPIO_AF5_SPI1);
    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.CRCPolynomial = 7;
    if (HAL_SPI_Init(&hspi1) != HAL_OK) Error_Handler();
}
void MX_USART2_UART_Init(void)
{
    __HAL_RCC_USART2_CLK_ENABLE();
    pins(GPIOA, GPIO_PIN_2 | GPIO_PIN_3, GPIO_MODE_AF_PP, GPIO_AF7_USART2);
    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Mode = UART_MODE_TX_RX;
    if (HAL_UART_Init(&huart2) != HAL_OK) Error_Handler();
}

static void pwm(TIM_HandleTypeDef *h, TIM_TypeDef *instance, uint32_t channel,
                GPIO_TypeDef *port, uint32_t pin, uint32_t af)
{
    TIM_OC_InitTypeDef oc = {0};
    h->Instance = instance;
    h->Init.Prescaler = (instance == TIM1) ? 7 : 3;
    h->Init.Period = 999;
    oc.OCMode = TIM_OCMODE_PWM1;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    if (HAL_TIM_PWM_Init(h) != HAL_OK || HAL_TIM_PWM_ConfigChannel(h, &oc, channel) != HAL_OK)
        Error_Handler();
    pins(port, pin, GPIO_MODE_AF_PP, af);
}
void MX_TIM1_Init(void)
{
    __HAL_RCC_TIM1_CLK_ENABLE();
    pwm(&htim1, TIM1, TIM_CHANNEL_3, GPIOA, GPIO_PIN_10, GPIO_AF1_TIM1);
}
void MX_TIM2_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();
    pwm(&htim2, TIM2, TIM_CHANNEL_2, GPIOA, GPIO_PIN_1, GPIO_AF1_TIM2);
}
void MX_TIM3_Init(void)
{
    __HAL_RCC_TIM3_CLK_ENABLE();
    pwm(&htim3, TIM3, TIM_CHANNEL_1, GPIOB, GPIO_PIN_4, GPIO_AF2_TIM3);
}
void MX_TIM4_Init(void)
{
    __HAL_RCC_TIM4_CLK_ENABLE();
    pwm(&htim4, TIM4, TIM_CHANNEL_4, GPIOB, GPIO_PIN_9, GPIO_AF2_TIM4);
}
