/* 对角速度做低通滤波，对三轴加速度分别做卡尔曼滤波。 */
#include "Com_filter.h"

#define ALPHA 0.15f

int16_t Common_Filter_LowPass(int16_t newValue, int16_t preFilteredValue)
{
    return ALPHA * newValue + (1 - ALPHA) * preFilteredValue;
}

KalmanFilter_Struct kfs[3] = {
    {0.02f, 0, 0, 0, 0.001f, 0.543f},
    {0.02f, 0, 0, 0, 0.001f, 0.543f},
    {0.02f, 0, 0, 0, 0.001f, 0.543f}};
float Common_Filter_KalmanFilter(KalmanFilter_Struct *kf, float input)
{
    kf->Now_P = kf->LastP + kf->Q;
    kf->Kg = kf->Now_P / (kf->Now_P + kf->R);
    kf->out = kf->out + kf->Kg * (input - kf->out);
    kf->LastP = (1 - kf->Kg) * kf->Now_P;
    return kf->out;
}
