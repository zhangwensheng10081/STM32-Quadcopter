
/*
 * This file is part of VL53L1 Platform
 *
 * Copyright (c) 2016, STMicroelectronics - All Rights Reserved
 *
 * License terms: BSD 3-clause "New" or "Revised" License.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

#include "vl53l1_platform.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

int8_t VL53L1_WriteMulti(uint16_t dev,uint16_t index,uint8_t *p,uint32_t n)
{
    return HAL_I2C_Mem_Write(&hi2c2,dev,index,I2C_MEMADD_SIZE_16BIT,p,n,4)==HAL_OK?0:-1;
}
int8_t VL53L1_ReadMulti(uint16_t dev,uint16_t index,uint8_t *p,uint32_t n)
{
    memset(p,0,n);
    return HAL_I2C_Mem_Read(&hi2c2,dev,index,I2C_MEMADD_SIZE_16BIT,p,n,4)==HAL_OK?0:-1;
}
int8_t VL53L1_WrByte(uint16_t d,uint16_t i,uint8_t v) { return VL53L1_WriteMulti(d,i,&v,1); }
int8_t VL53L1_WrWord(uint16_t d,uint16_t i,uint16_t v)
{
    uint8_t p[2]={v>>8,v};
    return VL53L1_WriteMulti(d,i,p,2);
}
int8_t VL53L1_WrDWord(uint16_t d,uint16_t i,uint32_t v)
{
    uint8_t p[4]={v>>24,v>>16,v>>8,v};
    return VL53L1_WriteMulti(d,i,p,4);
}
int8_t VL53L1_RdByte(uint16_t d,uint16_t i,uint8_t *v) { return VL53L1_ReadMulti(d,i,v,1); }
int8_t VL53L1_RdWord(uint16_t d,uint16_t i,uint16_t *v)
{
    uint8_t p[2];
    int8_t r=VL53L1_ReadMulti(d,i,p,2);
    *v=(p[0]<<8)|p[1];
    return r;
}
int8_t VL53L1_RdDWord(uint16_t d,uint16_t i,uint32_t *v)
{
    uint8_t p[4];
    int8_t r=VL53L1_ReadMulti(d,i,p,4);
    *v=((uint32_t)p[0]<<24)|(p[1]<<16)|(p[2]<<8)|p[3];
    return r;
}
int8_t VL53L1_WaitMs(uint16_t d,int32_t ms)
{
    (void)d;
    if (ms>0) vTaskDelay(ms);
    return 0;
}
