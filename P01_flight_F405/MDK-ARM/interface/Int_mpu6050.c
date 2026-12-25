/* 检查芯片身份并静止校准，连续读取加速度与角速度。 */
#include "Int_mpu6050.h"

static int32_t bias[6];

static uint8_t reg_write(uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(&hi2c1, MPU6050_ADDR_WRITE, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, 3) != HAL_OK;
}
static uint8_t read_sample(int16_t *v)
{
    uint8_t raw[14], ready=0;
    if (HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR_WRITE, MPU_INT_STA_REG,
                         I2C_MEMADD_SIZE_8BIT, &ready, 1, 2) != HAL_OK || !(ready & 1U)) return 1;
    if (HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR_WRITE, MPU_ACCEL_XOUTH_REG,
                         I2C_MEMADD_SIZE_8BIT, raw, sizeof(raw), 2) != HAL_OK) return 1;
    for (unsigned i=0; i<6; i++) {
        unsigned j = i < 3 ? i*2 : i*2+2;
        v[i] = (int16_t)((raw[j] << 8) | raw[j+1]);
    }
    return (v[0]==0 && v[1]==0 && v[2]==0) || (v[0]==-1 && v[1]==-1 && v[2]==-1);
}

uint8_t Int_MPU6050_Init(void)
{
    uint8_t id = 0;
    int16_t v[6], prev[6] = {0};
    int32_t sum[6] = {0};
    unsigned count = 0;
    if (HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR_WRITE, MPU_DEVICE_ID_REG,
                         I2C_MEMADD_SIZE_8BIT, &id, 1, 3) != HAL_OK || id!=0x68) return 1;
    if (reg_write(MPU_PWR_MGMT1_REG, 0x80)) return 1;
    vTaskDelay(110);
    if (reg_write(MPU_PWR_MGMT1_REG,1) || reg_write(MPU_PWR_MGMT2_REG,0) ||
        reg_write(MPU_GYRO_CFG_REG,0x18) || reg_write(MPU_ACCEL_CFG_REG,0) ||
        reg_write(MPU_INT_EN_REG,1) || reg_write(MPU_CFG_REG,1) || reg_write(MPU_SAMPLE_RATE_REG,1)) return 1;
    vTaskDelay(100);

    for (unsigned n=0; n<500; n++) {
        vTaskDelay(6);
        if (read_sample(v)) return 1;
        int stable = abs(v[0])<1400 && abs(v[1])<1400 && abs(v[2]-16384)<1600;
        for (unsigned i=0; i<6; i++) {
            if ((i>=3 && abs(v[i])>100) || abs(v[i]-prev[i])>(i<3?400:30)) stable=0;
            prev[i]=v[i];
        }
        if (!stable) count=0;
        for (unsigned i=0; i<6; i++) sum[i]=stable ? sum[i]+v[i] : 0;
        if (stable && ++count==100) {
            for (unsigned i=0; i<6; i++) bias[i]=sum[i]/100;
            bias[2]-=16384;
            return 0;
        }
    }
    return 2;
}

uint8_t Int_MPU6050_Get_Data(Gyro_Accel_Struct *data)
{
    int16_t v[6];
    if (read_sample(v)) return 1;
    for (unsigned i=0; i<6; i++) {
        int32_t x=v[i]-bias[i];
        v[i]=(int16_t)(x>32767?32767:(x< -32768?-32768:x));
    }
    data->accel.accel_x=v[0]; data->accel.accel_y=v[1]; data->accel.accel_z=v[2];
    data->gyro.gyro_x=v[3]; data->gyro.gyro_y=v[4]; data->gyro.gyro_z=v[5];
    return 0;
}
