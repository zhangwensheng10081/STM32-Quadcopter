/* 校验定长遥控帧，全部字段合法后更新指令。 */
#include "App_receive_data.h"

static uint16_t be16(const uint8_t *p) { return ((uint16_t)p[0]<<8) | p[1]; }

int App_decode_frame(const uint8_t *p, Remote_Data *rc)
{
    uint32_t sum=0;
    if (p[0]!='s' || p[1]!='g' || p[2]!='g') return 0;
    for (int i=0;i<13;i++) sum+=p[i];
    if (be16(p+13)!=0 || be16(p+15)!=sum || p[11]>1 || p[12]>1) return 0;
    for (int j=3;j<=9;j+=2) if (be16(p+j)>1000) return 0;
    rc->thr=be16(p+3); rc->yaw=be16(p+5);
    rc->pit=be16(p+7); rc->rol=be16(p+9);
    rc->shutdown=p[11]; rc->fix_height=p[12];
    return 1;
}
