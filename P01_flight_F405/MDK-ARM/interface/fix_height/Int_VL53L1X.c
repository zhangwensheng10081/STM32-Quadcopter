/* 启动测距并判断数据就绪、测量状态和距离范围。 */
#include "Int_VL53L1X.h"
#include "main.h"
#define DEV 0x52

int Int_VL53L1X_Init(void)
{
    uint8_t ready=0;
    uint16_t id=0;
    HAL_GPIO_WritePin(VX_XSHUT_GPIO_Port,VX_XSHUT_Pin,GPIO_PIN_RESET);
    vTaskDelay(3);
    HAL_GPIO_WritePin(VX_XSHUT_GPIO_Port,VX_XSHUT_Pin,GPIO_PIN_SET);
    for (int i=0;i<50 && !ready;i++) {
        vTaskDelay(3);
        if (VL53L1X_BootState(DEV,&ready)) return 1;
    }
    return !ready || VL53L1_RdWord(DEV,0x010F,&id) || id!=0xEACC ||
        VL53L1X_SensorInit(DEV) || VL53L1X_SetDistanceMode(DEV,2) ||
        VL53L1X_SetTimingBudgetInMs(DEV,20) || VL53L1X_SetInterMeasurementInMs(DEV,24) ||
        VL53L1X_StartRanging(DEV);
}

int Int_VL53L1X_Read(uint16_t *mm)
{
    uint8_t ready=0, status=255;
    if (VL53L1X_CheckForDataReady(DEV,&ready)) return -2;
    if (!ready) return 0;
    int error=VL53L1X_GetRangeStatus(DEV,&status);
    if (!error && !status) error=VL53L1X_GetDistance(DEV,mm);
    if (VL53L1X_ClearInterrupt(DEV) || error) return -2;
    return (status || *mm<50 || *mm>4000) ? -1 : 1;
}
