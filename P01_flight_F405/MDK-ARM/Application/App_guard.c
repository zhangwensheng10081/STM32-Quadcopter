/* 处理油门解锁、电压判定、模式切换和故障锁存。 */
#include "App_guard.h"

static uint8_t advance(uint8_t v, int condition)
{
    return condition ? (v<20 ? v+1 : v) : 0;
}

void Guard_Battery(Guard *g, uint16_t mv)
{
    int valid = mv>=2000 && mv<=4400;
    g->bad_count = advance(g->bad_count,!valid);
    g->low_count = advance(g->low_count,valid && mv<BAT_WARN_MV);
    g->crit_count = advance(g->crit_count,valid && mv<BAT_CRIT_MV);
    g->good_count = advance(g->good_count,valid && mv>=BAT_WARN_MV+100);
    if (g->bad_count>=5) g->faults |= BAT_INVALID;
    if (g->low_count>=5) g->faults |= BAT_LOW;
    if (g->crit_count>=10) g->faults |= BAT_CRITICAL;
    if (g->good_count>=10) g->faults &= ~(BAT_LOW|BAT_CRITICAL|BAT_INVALID);
}

static void unlock(Guard *g, uint32_t now, int16_t throttle)
{
    switch (g->arm) {
    case FREE:
        if (throttle>=900) { g->arm=MAX; g->since=now; }
        break;
    case MAX:
        if (throttle<900) {
            g->arm = now-g->since>=1000 ? LEAVE_MAX : FREE;
            g->since=now;
        }
        break;
    case LEAVE_MAX:
        if (now-g->since>3000) g->arm=FREE;
        else if (throttle<50) { g->arm=MIN; g->since=now; }
        break;
    case MIN:
        if (throttle>=50) g->arm=FREE;
        else if (now-g->since>=1000) { g->arm=FREE; g->mode=NORMAL; }
        break;
    default: g->arm=FREE; break;
    }
}

void Guard_Update(Guard *g, uint32_t now, uint8_t fresh, uint8_t linked,
                  const Remote_Data *rc, uint8_t imu_ok, uint8_t range_ok)
{
    if (!linked) fresh=0;
    if (linked) g->faults &= ~NO_LINK;
    else g->faults |= NO_LINK;
    if (range_ok) g->faults &= ~RANGE_INVALID;
    else g->faults |= RANGE_INVALID;
    g->missed=advance(g->missed,!imu_ok && !(g->faults & (IMU_IO|IMU_CAL)));
    if (g->missed>=3) g->faults |= IMU_LOST;

    if (g->faults & (IMU_IO|IMU_CAL|IMU_LOST|BAD_ANGLE|RADIO_INIT|CONTROL_LATE)) {
        g->mode=IDLE;
        g->arm=FREE;
        return;
    }
    if (g->mode==FAIL) {
        if (now-g->ramp_start>=RAMP_MS) g->mode=IDLE;
        return;
    }
    if (g->mode==IDLE) {
        if (fresh && rc->shutdown && rc->thr<50) g->shutdown=1;
        if (g->shutdown || !imu_ok || (g->faults & (NO_LINK|BAT_LOW|BAT_CRITICAL|BAT_INVALID))) {
            g->arm=FREE;
        } else if (fresh) unlock(g,now,rc->thr);
        return;
    }
    if (fresh && linked && rc->shutdown && rc->thr<50) {
        g->mode=IDLE;
        g->arm=FREE;
        return;
    }
    if (!linked || (g->faults & BAT_CRITICAL)) {
        g->mode=FAIL;
        g->ramp_start=now;
        g->arm=FREE;
        return;
    }
    if (!range_ok || rc->thr<50) g->mode=NORMAL;
    else if (fresh && rc->fix_height) g->mode=g->mode==NORMAL ? FIX_HEIGHT : NORMAL;
}
