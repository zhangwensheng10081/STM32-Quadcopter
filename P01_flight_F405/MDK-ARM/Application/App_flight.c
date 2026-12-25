/* 融合六轴数据，根据角度与角速度反馈计算四路电机输出。 */
#include "App_flight.h"

Gyro_Accel_Struct gyro_accel_data = {0};
Euler_struct euler_angle = {0};
Gyro_struct last_gyro = {0};

Motor_Struct left_top_motor = {.tim = &htim3, .channel = TIM_CHANNEL_1, .speed = 0};
Motor_Struct left_bottom_motor = {.tim = &htim4, .channel = TIM_CHANNEL_4, .speed = 0};
Motor_Struct right_top_motor = {.tim = &htim2, .channel = TIM_CHANNEL_2, .speed = 0};
Motor_Struct right_bottom_motor = {.tim = &htim1, .channel = TIM_CHANNEL_3, .speed = 0};

PID_Struct pitch_pid = {.kp = -7.00, .ki = 0.00, .kd = 0.00};

PID_Struct gyro_y_pid = {.kp = 3.00, .ki = 0.00, .kd = 0.50};

PID_Struct roll_pid = {.kp = -7.00, .ki = 0.00, .kd = 0.00};

PID_Struct gyro_x_pid = {.kp = 3.00, .ki = 0.00, .kd = 0.50};

PID_Struct yaw_pid = {.kp = -3.00, .ki = 0.00, .kd = 0.00};

PID_Struct gyro_z_pid = {.kp = -5.00, .ki = 0.00, .kd = 0.00};

PID_Struct height_pid = {.kp = -0.60, .ki = 0.00, .kd = -0.20};

static Motor_Struct *const motor[4]={&left_top_motor,&left_bottom_motor,&right_top_motor,&right_bottom_motor};
static PID_Struct *const pid[7]={&pitch_pid,&roll_pid,&yaw_pid,&gyro_y_pid,&gyro_x_pid,&gyro_z_pid,&height_pid};

void Flight_Init(void)
{
    for (int i=0;i<4;i++) Int_motor_start(motor[i]);
}
int Flight_Sample(float dt)
{
    if (Int_MPU6050_Get_Data(&gyro_accel_data)) return 0;
    Gyro_struct *g=&gyro_accel_data.gyro;
    Accel_struct *a=&gyro_accel_data.accel;
    g->gyro_x=Common_Filter_LowPass(g->gyro_x,last_gyro.gyro_x);
    g->gyro_y=Common_Filter_LowPass(g->gyro_y,last_gyro.gyro_y);
    g->gyro_z=Common_Filter_LowPass(g->gyro_z,last_gyro.gyro_z);
    last_gyro=*g;
    a->accel_x=Common_Filter_KalmanFilter(&kfs[0],a->accel_x);
    a->accel_y=Common_Filter_KalmanFilter(&kfs[1],a->accel_y);
    a->accel_z=Common_Filter_KalmanFilter(&kfs[2],a->accel_z);
    Common_IMU_GetEulerAngle(&gyro_accel_data,&euler_angle,dt);
    return 1;
}

static float clamp(float x,float lo,float hi)
{
    return x>hi ? hi : (x<lo ? lo : x);
}

static void control(const Remote_Data *rc, float dt)
{
    const float scale=2000.0f/32768.0f;
    pitch_pid.desire=(rc->pit-500)/20.0f;
    roll_pid.desire=(rc->rol-500)/20.0f;
    yaw_pid.desire=(rc->yaw-500)/50.0f;
    pitch_pid.measure=euler_angle.pitch;
    roll_pid.measure=euler_angle.roll;
    yaw_pid.measure=euler_angle.yaw;
    gyro_y_pid.measure=gyro_accel_data.gyro.gyro_y*scale;
    gyro_x_pid.measure=gyro_accel_data.gyro.gyro_x*scale;
    gyro_z_pid.measure=gyro_accel_data.gyro.gyro_z*scale;
    Com_PID_Calc_Chain(&pitch_pid,&gyro_y_pid,dt);
    Com_PID_Calc_Chain(&roll_pid,&gyro_x_pid,dt);
    Com_PID_Calc_Chain(&yaw_pid,&gyro_z_pid,dt);
}

void Flight_Output(Guard *g,const Remote_Data *rc,uint32_t now,float dt,
                   uint16_t mm,uint32_t sample_tick,int valid)
{
    static Flight_State previous=IDLE;
    static int16_t start[4];
    static uint32_t last_height;
    if (g->mode==FAIL) {
        if (previous!=FAIL) for (int i=0;i<4;i++) start[i]=motor[i]->speed;
        uint32_t left=RAMP_MS-(now-g->ramp_start);
        for (int i=0;i<4;i++) motor[i]->speed=(int16_t)(start[i]*left/RAMP_MS);
    } else if (g->mode==IDLE || rc->thr<50) {
        for (int i=0;i<4;i++) motor[i]->speed=0;
        for (int i=0;i<7;i++) PID_Reset(pid[i]);
    } else {
        if (g->mode!=FIX_HEIGHT) PID_Reset(&height_pid);
        else if (previous!=FIX_HEIGHT) {
            PID_Reset(&height_pid);
            height_pid.desire=mm;
            last_height=sample_tick;
        } else if (sample_tick!=last_height) {
            height_pid.measure=mm;
            Com_PID_Calc(&height_pid,(sample_tick-last_height)*0.001f);
            last_height=sample_tick;
        }
        if (valid) {
            control(rc,dt);
            float t=rc->thr+clamp(height_pid.output,-120.0f,120.0f);
            float x=gyro_x_pid.output, y=gyro_y_pid.output;
            float z=clamp(gyro_z_pid.output,-100.0f,100.0f);
            float mix[4]={t+y-x+z,t-y-x-z,t+y+x-z,t-y+x+z};
            for (int i=0;i<4;i++) {
                if (!isfinite(mix[i])) {
                    g->faults|=BAD_ANGLE;
                    g->mode=IDLE;
                    for (int j=0;j<4;j++) motor[j]->speed=0;
                    break;
                }
                motor[i]->speed=(int16_t)clamp(mix[i],0.0f,700.0f);
            }
        }
    }
    previous=g->mode;
    for (int i=0;i<4;i++) Int_motor_set_speed(motor[i]);
}
