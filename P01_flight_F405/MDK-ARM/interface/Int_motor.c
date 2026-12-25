/* 启动定时器并更新电机 PWM 比较值。 */
#include "Int_motor.h"

void Int_motor_set_speed(Motor_Struct *motor)
{
    if (motor->speed > 1000)
    {
        debug_printf("motor speed is too big\r\n");
        return;
    }

    __HAL_TIM_SET_COMPARE(motor->tim, motor->channel, motor->speed);
}

void Int_motor_start(Motor_Struct *motor)
{
    __HAL_TIM_SET_COMPARE(motor->tim, motor->channel,0);
    if (HAL_TIM_PWM_Start(motor->tim, motor->channel) != HAL_OK) Error_Handler();
}
