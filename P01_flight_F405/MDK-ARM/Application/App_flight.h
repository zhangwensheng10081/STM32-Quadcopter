#pragma once
#include "App_guard.h"
#include "Com_filter.h"
#include "Com_imu.h"
#include "Com_pid.h"
#include "Int_motor.h"
#include "Int_mpu6050.h"
extern Euler_struct euler_angle;
void Flight_Init(void);
int Flight_Sample(float dt);
void Flight_Output(Guard *g, const Remote_Data *rc, uint32_t now, float dt,
                   uint16_t mm, uint32_t sample_tick, int valid);
