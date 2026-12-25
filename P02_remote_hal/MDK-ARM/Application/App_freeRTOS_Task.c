/* 调度通信、摇杆、按键、显示和电源任务。 */
#include "App_freeRTOS_Task.h"

void power_task(void *args);

#define POWER_TASK_STACK_SIZE 128

#define POWER_TASK_PRIORITY 4
TaskHandle_t power_task_handle;
#define POWER_TASK_PERIOD 10000

void com_task(void *args);
#define COM_TASK_STACK_SIZE 128
#define COM_TASK_PRIORITY 3
TaskHandle_t com_task_handle;

#define COM_TASK_PERIOD 10

void key_task(void *args);
#define KEY_TASK_STACK_SIZE 128
#define KEY_TASK_PRIORITY 2
TaskHandle_t key_task_handle;

#define KEY_TASK_PERIOD 20

void joy_task(void *args);
#define JOY_TASK_STACK_SIZE 128
#define JOY_TASK_PRIORITY 2
TaskHandle_t joy_task_handle;

#define JOY_TASK_PERIOD 20

void oled_task(void *args);
#define OLED_TASK_STACK_SIZE 128
#define OLED_TASK_PRIORITY 1
TaskHandle_t oled_task_handle;
#define OLED_TASK_PERIOD 100

void App_freeRTOS_start(void)
{

    xTaskCreate(power_task, "power_task", POWER_TASK_STACK_SIZE, NULL, POWER_TASK_PRIORITY, &power_task_handle);

    xTaskCreate(com_task, "com_task", COM_TASK_STACK_SIZE, NULL, COM_TASK_PRIORITY, &com_task_handle);

    xTaskCreate(key_task, "key_task", KEY_TASK_STACK_SIZE, NULL, KEY_TASK_PRIORITY, &key_task_handle);

    xTaskCreate(joy_task, "joy_task", JOY_TASK_STACK_SIZE, NULL, JOY_TASK_PRIORITY, &joy_task_handle);

    xTaskCreate(oled_task, "oled_task", OLED_TASK_STACK_SIZE, NULL, OLED_TASK_PRIORITY, &oled_task_handle);

    vTaskStartScheduler();
}

void power_task(void *args)
{

    TickType_t xLastWakeTime = xTaskGetTickCount();
    while (1)
    {

        vTaskDelayUntil(&xLastWakeTime, POWER_TASK_PERIOD);

        Int_IP5305T_start();
    }
}

void joy_task(void *args)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();

    Int_joystick_init();
    while (1)
    {

        App_process_joystick_data();
        vTaskDelayUntil(&xLastWakeTime, JOY_TASK_PERIOD);
    }
}

void key_task(void *args)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    while (1)
    {

        App_process_key_data();
        vTaskDelayUntil(&xLastWakeTime, KEY_TASK_PERIOD);
    }
}

void com_task(void *args)
{

    while (1)
    {

        App_transmit_data();

        vTaskDelay(COM_TASK_PERIOD);
    }
}

void oled_task(void *args)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    App_display_init();

    while (1)
    {
        App_display_show();

        vTaskDelayUntil(&xLastWakeTime, OLED_TASK_PERIOD);
    }
}
