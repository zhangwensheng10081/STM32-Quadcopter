#include "App_guard.h"
#include "App_receive_data.h"
#include "Com_pid.h"
#include <assert.h>
#include <stdio.h>
#include <math.h>

static void sum(uint8_t *p) {
    unsigned n=0;
    for(int i=0;i<13;i++) n+=p[i];
    p[15]=n>>8; p[16]=n;
}
int main(void)
{
    uint8_t p[17]={'s','g','g',0x02,0x58,1,244,1,244,1,244};
    Remote_Data rc={0};
    sum(p);
    assert(App_decode_frame(p,&rc) && rc.thr==600 && rc.rol==500);
    p[0]='a'; sum(p); assert(!App_decode_frame(p,&rc));
    p[0]='s'; sum(p); p[16]^=1; assert(!App_decode_frame(p,&rc));
    p[12]=2; sum(p); assert(!App_decode_frame(p,&rc));
    p[12]=0; p[3]=4; sum(p); assert(!App_decode_frame(p,&rc) && rc.thr==600);
    assert(Link_Alive(149,0) && !Link_Alive(150,0));
    assert(Link_Alive(40,UINT32_MAX-80) && !Link_Alive(80,UINT32_MAX-80));
    Guard g={0};
    rc.thr=999;
    Guard_Update(&g,0,1,1,&rc,1,1);
    Guard_Update(&g,800,0,0,&rc,1,1);
    assert(g.arm==FREE);
    Guard_Update(&g,1000,1,1,&rc,1,1);
    rc.thr=0;
    Guard_Update(&g,2100,1,1,&rc,1,1);
    Guard_Update(&g,2120,1,1,&rc,1,1);
    Guard_Update(&g,3120,0,1,&rc,1,1);
    assert(g.mode==IDLE);
    Guard_Update(&g,3130,1,1,&rc,1,1);
    assert(g.mode==NORMAL);
    rc.thr=450; rc.fix_height=1;
    Guard_Update(&g,3200,1,1,&rc,1,1);
    assert(g.mode==FIX_HEIGHT);
    Guard_Update(&g,3206,0,1,&rc,1,1);
    assert(g.mode==FIX_HEIGHT);
    Guard_Update(&g,3240,1,1,&rc,1,0);
    assert(g.mode==NORMAL && (g.faults&RANGE_INVALID));
    rc.fix_height=0; rc.shutdown=1;
    Guard_Update(&g,3300,1,1,&rc,1,1);
    assert(g.mode==NORMAL && !g.shutdown);
    Guard_Update(&g,3500,0,0,&rc,1,1);
    assert(g.mode==FAIL);
    Guard_Update(&g,5499,1,1,&rc,1,1);
    assert(g.mode==FAIL);
    Guard_Update(&g,5500,1,1,&rc,1,1);
    assert(g.mode==IDLE && !g.shutdown);
    rc.thr=0;
    Guard_Update(&g,5520,1,1,&rc,1,1);
    assert(g.shutdown);
    g=(Guard){.mode=NORMAL}; rc.shutdown=0;
    for(int i=0;i<9;i++) Guard_Battery(&g,3200);
    assert((g.faults&BAT_LOW) && !(g.faults&BAT_CRITICAL));
    Guard_Battery(&g,3200);
    Guard_Update(&g,1,1,1,&rc,1,1);
    assert(g.mode==FAIL && (g.faults&BAT_CRITICAL));
    for(int i=0;i<10;i++) Guard_Battery(&g,3700);
    assert(!g.faults);
    for(int i=0;i<5;i++) Guard_Battery(&g,0);
    assert(g.faults&BAT_INVALID);
    g=(Guard){.mode=NORMAL};
    for(int i=0;i<2;i++) Guard_Update(&g,i,1,1,&rc,0,1);
    assert(g.mode==NORMAL);
    Guard_Update(&g,3,1,1,&rc,0,1);
    assert(g.mode==IDLE && (g.faults&IMU_LOST));
    rc.thr=1000;
    Guard_Update(&g,10,1,1,&rc,1,1);
    assert(g.arm==FREE);
    PID_Struct pid={.kd=1};
    Com_PID_Calc(&pid,0.024f);
    pid.measure=12;
    Com_PID_Calc(&pid,0.024f);
    assert(fabsf(pid.output-500)<0.01f);
    PID_Reset(&pid);
    Com_PID_Calc(&pid,0.006f);
    assert(pid.output==0);
    puts("PASS: frame, link, wrap, arm, mode, ramp, power, IMU, battery, PID");
    return 0;
}
