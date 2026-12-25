/* 按采样间隔更新 PID，支持串级控制、积分限幅和状态复位。 */
#include "Com_pid.h"

void PID_Reset(PID_Struct *p)
{
    p->integral=0;
    p->output=0;
    p->ready=0;
}

void Com_PID_Calc(PID_Struct *p, float dt)
{
    p->err=p->measure-p->desire;
    float rate=p->ready ? (p->err-p->last_err)/dt : 0.0f;
    if (p->ki!=0.0f) {
        p->integral+=p->ki*p->err*dt;
        if (p->integral>100.0f) p->integral=100.0f;
        if (p->integral< -100.0f) p->integral= -100.0f;
    }
    p->output=p->kp*p->err+p->integral+p->kd*rate;
    p->last_err=p->err;
    p->ready=1;
}
void Com_PID_Calc_Chain(PID_Struct *outer, PID_Struct *inner, float dt)
{
    Com_PID_Calc(outer,dt);
    inner->desire=outer->output;
    Com_PID_Calc(inner,dt);
}
