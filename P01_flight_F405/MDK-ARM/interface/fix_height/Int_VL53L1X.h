#pragma once
#include "VL53L1X_api.h"
#include "FreeRTOS.h"
#include "task.h"
int Int_VL53L1X_Init(void);
int Int_VL53L1X_Read(uint16_t *mm);
