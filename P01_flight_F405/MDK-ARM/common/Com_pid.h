#pragma once
#include <stdint.h>
typedef struct {
    float kp,ki,kd;
    float err,desire,measure,last_err,integral,output;
    uint8_t ready;
} PID_Struct;
void PID_Reset(PID_Struct *p);
void Com_PID_Calc(PID_Struct *p, float dt);
void Com_PID_Calc_Chain(PID_Struct *outer, PID_Struct *inner, float dt);
