/* 调度飞控、通信、测距、电源和状态任务。 */
#include "App_freeRTOS_Task.h"
#include "App_receive_data.h"
#include "App_flight.h"
#include "Int_NRF24L01.h"
#include "Int_VL53L1X.h"
#include "Int_bat_ADC.h"
#include "Int_IP5305T.h"
#include "Int_led.h"

static TaskHandle_t power_handle;
static Guard guard;
static volatile uint16_t battery;
static volatile uint32_t faults=NO_LINK | BAT_INVALID | RANGE_INVALID;
static volatile Flight_State mode;
static struct {
    Remote_Data data;
    uint32_t tick;
    uint8_t seen, pending;
} link;
static struct { uint32_t tick; uint16_t mm; } height;

static void power_task(void *arg)
{
    for (;;) {
        if (ulTaskNotifyTake(pdTRUE,10000)) {
            Int_IP5305T_shutdown();
            vTaskSuspend(NULL);
        } else Int_IP5305T_start();
    }
}

static void com_task(void *arg)
{
    uint8_t packet[NRF24_PAYLOAD_SIZE], reply[NRF24_PAYLOAD_SIZE]={0};
    Remote_Data rc;
    for (;;) {
        if (!Int_NRF24L01_RxPacket(packet) && App_decode_frame(packet,&rc)) {
            taskENTER_CRITICAL();
            link.data=rc;
            link.tick=xTaskGetTickCount();
            link.seen=link.pending=1;
            taskEXIT_CRITICAL();
            unsigned cv=(battery+5)/10;
            if (cv>440 || cv<200) strcpy((char*)reply,"-.--");
            else sprintf((char*)reply,"%u.%02u",cv/100,cv%100);
            vTaskDelay(2);
            (void)Int_NRF24L01_TxPacket(reply);
        }
        vTaskDelay(10);
    }
}

static void range_task(void *arg)
{
    for (;;) {
        if (!Int_VL53L1X_Init()) {
            uint32_t last=xTaskGetTickCount();
            for (;;) {
                uint16_t mm=0;
                int result=Int_VL53L1X_Read(&mm);
                if (result!=0) {
                    last=xTaskGetTickCount();
                    taskENTER_CRITICAL();
                    height.tick=last;
                    height.mm=result==1 ? mm : 0;
                    taskEXIT_CRITICAL();
                }
                if (result==-2 || xTaskGetTickCount()-last>500) break;
                vTaskDelay(6);
            }
        }
        vTaskDelay(1000);
    }
}

static void flight_task(void *arg)
{
    Remote_Data rc;
    guard.faults|=BAT_INVALID;
    faults=guard.faults | NO_LINK | RANGE_INVALID;
    int init=Int_MPU6050_Init();
    if (init) guard.faults|=init==2 ? IMU_CAL : IMU_IO;
    if (!init && !(guard.faults & RADIO_INIT)) Flight_Init();
    taskENTER_CRITICAL();
    link.seen=link.pending=0;
    taskEXIT_CRITICAL();
    TickType_t wake=xTaskGetTickCount(), previous=wake-CONTROL_MS, bat_tick=wake-100;
    uint8_t notified=0;
    for (;;) {
        taskENTER_CRITICAL();
        uint32_t now=xTaskGetTickCount();
        rc=link.data;
        uint8_t fresh=link.pending;
        link.pending=0;
        uint8_t linked=link.seen && Link_Alive(now,link.tick);
        if (!linked) link.seen=0;
        uint16_t mm=height.mm;
        uint32_t ts=height.tick;
        if (now-ts>=RANGE_TIMEOUT_MS) height.mm=mm=0;
        taskEXIT_CRITICAL();

        if (now-bat_tick>=100) {
            bat_tick=now;
            battery=Int_bat_ADC_Read();
            Guard_Battery(&guard,battery);
        }
        uint32_t delta=now-previous;
        if (delta>30 && guard.mode!=IDLE) guard.faults|=CONTROL_LATE;
        float dt=delta ? delta*0.001f : 0.006f;
        int valid=!init && Flight_Sample(dt);
        if (valid) {
            previous=now;
            if (!isfinite(euler_angle.pitch) || !isfinite(euler_angle.roll) || !isfinite(euler_angle.yaw)
                || fabsf(euler_angle.pitch)>65 || fabsf(euler_angle.roll)>65)
                guard.faults|=BAD_ANGLE;
        }
        Guard_Update(&guard,now,fresh,linked,&rc,valid,mm!=0);
        Flight_Output(&guard,&rc,now,dt,mm,ts,valid);
        if (guard.shutdown && !notified) {
            notified=1;
            xTaskNotifyGive(power_handle);
        }
        faults=guard.faults;
        mode=guard.mode;
        if (xTaskGetTickCount()-wake>=CONTROL_MS) wake=xTaskGetTickCount();
        vTaskDelayUntil(&wake,CONTROL_MS);
    }
}

static void led_task(void *arg)
{
    uint32_t last=~0U, phase=0;
    for (;;) {
        uint32_t f=faults;
        GPIO_PinState pulse=(phase++ & 1) ? GPIO_PIN_SET : GPIO_PIN_RESET;
        HAL_GPIO_WritePin(GPIOA,LED1_Pin,(f&NO_LINK)?GPIO_PIN_SET:GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOA,LED2_Pin,(f&(BAT_INVALID|BAT_LOW|BAT_CRITICAL))?pulse:GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOB,LED3_Pin,mode==IDLE?GPIO_PIN_SET:mode==FAIL?pulse:GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB,LED4_Pin,(f&~NO_LINK)?pulse:mode==FIX_HEIGHT?GPIO_PIN_RESET:GPIO_PIN_SET);
        if (f!=last) {
            printf("fault=0x%03lX mode=%u bat=%umV\r\n",(unsigned long)f,(unsigned)mode,battery);
            last=f;
        }
        vTaskDelay(200);
    }
}

static void create(TaskFunction_t fn,const char *name,unsigned priority,TaskHandle_t *handle)
{
    if (xTaskCreate(fn,name,512,NULL,priority,handle)!=pdPASS) Error_Handler();
}

void App_freeRTOS_start(void)
{
    Int_bat_ADC_Init();
    if (Int_NRF24L01_Init()) guard.faults|=RADIO_INIT;
    create(power_task,"power",2,&power_handle);
    if (!(guard.faults&RADIO_INIT)) create(com_task,"radio",3,NULL);
    create(range_task,"range",2,NULL);
    create(led_task,"status",1,NULL);
    create(flight_task,"flight",4,NULL);
    vTaskStartScheduler();
}
