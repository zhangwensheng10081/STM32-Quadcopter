/* 显示射频信道、电压和四个摇杆通道。 */
#include "App_display.h"
extern Remote_Data remote_data;

extern uint8_t post_buff[NRF24_PAYLOAD_SIZE];
void App_display_show_bar(uint8_t x, uint8_t y, uint8_t count)
{
    if (count < 13)
    {
        OLED_Show_CH(x, y, 6 + count, 12, 1);
    }
}

void App_display_init(void)
{
    OLED_Init();
}

void App_display_show(void)
{

    OLED_ShowString(LINE1_BEGIN, Y0, "F405 LINK", 12, 1);

    uint8_t buff[4] = {0};
    sprintf((char *)buff, "%03d", NRF24_CHANNEL);
    OLED_ShowString(LINE2_BEGIN, Y1, buff, 12, 1);

    OLED_ShowString(LINE2_BEGIN + 64, Y1, "V:  ", 12, 1);
    OLED_ShowString(LINE2_BEGIN + 88, Y1, post_buff, 12, 1);

    uint8_t count = 0;

    OLED_ShowString(LINE3_BEGIN, Y2, "THR:", 12, 1);
    if (remote_data.thr > 500)
    {
        count = (remote_data.thr - 500) / 41;

        App_display_show_bar(BAR1_BEGING, Y2, 12);
        App_display_show_bar(BAR2_BEGING, Y2, count);
    }
    else
    {
        count = (remote_data.thr) / 41;

        App_display_show_bar(BAR1_BEGING, Y2, count);
        App_display_show_bar(BAR2_BEGING, Y2, 0);
    }

    OLED_ShowString(LINE3_BEGIN2, Y2, "ROL:", 12, 1);

    if (remote_data.rol > 500)
    {
        count = (remote_data.rol - 500) / 41;

        App_display_show_bar(BAR1_BEGING2, Y2, 12);
        App_display_show_bar(BAR2_BEGING2, Y2, count);
    }
    else
    {
        count = (remote_data.rol) / 41;

        App_display_show_bar(BAR1_BEGING2, Y2, count);
        App_display_show_bar(BAR2_BEGING2, Y2, 0);
    }

    OLED_ShowString(LINE4_BEGIN, Y3, "YAW:", 12, 1);
    if (remote_data.yaw > 500)
    {
        count = (remote_data.yaw - 500) / 41;

        App_display_show_bar(BAR1_BEGING, Y3, 12);
        App_display_show_bar(BAR2_BEGING, Y3, count);
    }
    else
    {
        count = (remote_data.yaw) / 41;

        App_display_show_bar(BAR1_BEGING, Y3, count);
        App_display_show_bar(BAR2_BEGING, Y3, 0);
    }

    OLED_ShowString(LINE4_BEGIN2, Y3, "PIT:", 12, 1);

    if (remote_data.pit > 500)
    {
        count = (remote_data.pit - 500) / 41;

        App_display_show_bar(BAR1_BEGING2, Y3, 12);
        App_display_show_bar(BAR2_BEGING2, Y3, count);
    }
    else
    {
        count = (remote_data.pit) / 41;

        App_display_show_bar(BAR1_BEGING2, Y3, count);
        App_display_show_bar(BAR2_BEGING2, Y3, 0);
    }

    OLED_Refresh_Gram();
}
