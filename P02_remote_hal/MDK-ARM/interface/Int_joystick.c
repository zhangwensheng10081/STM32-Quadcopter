/* 按油门、偏航、俯仰、横滚的顺序读取 DMA 缓冲区。 */
#include "Int_joystick.h"

uint16_t adc_buff[4] = {0};

void Int_joystick_init(void)
{

    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_buff,4);
}

void Int_joystick_get(Joystick_Struct *joystick)
{

    joystick->thr = adc_buff[0];
    joystick->yaw = adc_buff[1];
    joystick->pit = adc_buff[2];
    joystick->rol = adc_buff[3];
}
