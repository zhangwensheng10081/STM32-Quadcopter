/* 采集 PB1 电压，按等阻分压换算为毫伏。 */
#include "Int_bat_ADC.h"

void Int_bat_ADC_Init(void)
{
    HAL_GPIO_WritePin(BAT_ADC_EN_GPIO_Port, BAT_ADC_EN_Pin, GPIO_PIN_RESET);
    __HAL_RCC_ADC1_CLK_ENABLE();
    ADC123_COMMON->CCR = ADC_CCR_ADCPRE_0;
    ADC1->SMPR2 = ADC_SMPR2_SMP9;
    ADC1->SQR3 = 9;
    ADC1->CR2 = ADC_CR2_CONT | ADC_CR2_ADON;
    HAL_Delay(2);
    ADC1->CR2 |= ADC_CR2_SWSTART;
}
uint16_t Int_bat_ADC_Read(void)
{
    if (!(ADC1->SR & ADC_SR_EOC)) return 0;
    uint32_t raw=ADC1->DR;
    ADC1->SR = 0;
    return (uint16_t)((raw*6600U+2047U)/4095U);
}
