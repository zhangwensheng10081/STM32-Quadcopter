#pragma once
#include <stdint.h>
#include "Com_config.h"

#define LINK_TIMEOUT_MS 150U
#define RANGE_TIMEOUT_MS 120U
#define BAT_WARN_MV 3500U
#define BAT_CRIT_MV 3250U
#define RAMP_MS 2000U
#define CONTROL_MS 6U

enum {
    NO_LINK=1, IMU_IO=2, IMU_CAL=4, IMU_LOST=8,
    BAD_ANGLE=16, RANGE_INVALID=32, BAT_LOW=64, BAT_CRITICAL=128,
    BAT_INVALID=256, RADIO_INIT=512, CONTROL_LATE=1024
};
typedef struct {
    Flight_State mode;
    Thr_state arm;
    uint32_t faults, since, ramp_start;
    uint8_t low_count, crit_count, bad_count, good_count, missed;
    uint8_t shutdown;
} Guard;

static inline uint8_t Link_Alive(uint32_t now,uint32_t tick) { return now-tick<LINK_TIMEOUT_MS; }
void Guard_Battery(Guard *g, uint16_t mv);
void Guard_Update(Guard *g, uint32_t now, uint8_t fresh, uint8_t linked,
                  const Remote_Data *rc, uint8_t imu_ok, uint8_t range_ok);
