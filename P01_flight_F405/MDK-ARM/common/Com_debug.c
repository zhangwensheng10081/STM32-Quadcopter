/* 将标准输出重定向至调试串口。 */
#include "Com_debug.h"

int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, 1000);

    return ch;
}
