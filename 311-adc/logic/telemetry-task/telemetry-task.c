#include "telemetry-task/telemetry-task.h"

#include <stddef.h>

#include "platform/platform.h"
#include "systime/systime.h"

// меньший период прибор не успевает выдерживать
#define TELEMETRY_MIN_PERIOD_MS 10

static telemetry_state_t telemetry_state = TELEMETRY_STATE_IDLE;
static telemetry_task_callback_t record_callback = NULL;
static uint32_t telemetry_period_ms = 0;
static uint64_t last_record_us = 0;

static uint64_t period_us(void)
{
    return (uint64_t)telemetry_period_ms * 1000;
}

void telemetry_task_init(telemetry_task_callback_t on_record)
{
    record_callback = on_record;
    telemetry_state = TELEMETRY_STATE_IDLE;
}

bool telemetry_task_start(uint32_t period_ms)
{
    if (period_ms < TELEMETRY_MIN_PERIOD_MS)
    {
        return false;
    }

    telemetry_period_ms = period_ms;

    // метка в прошлом: первая запись случится на ближайшей итерации
    last_record_us = systime_us() - period_us();
    telemetry_state = TELEMETRY_STATE_RUN;
    return true;
}

void telemetry_task_stop(void)
{
    telemetry_state = TELEMETRY_STATE_IDLE;
}

telemetry_state_t telemetry_task_get_state(void)
{
    return telemetry_state;
}

uint32_t telemetry_task_get_period_ms(void)
{
    return telemetry_period_ms;
}

void telemetry_task_handle(void)
{
    switch (telemetry_state)
    {
    case TELEMETRY_STATE_IDLE:
        break;

    case TELEMETRY_STATE_RUN:
        if (systime_period_elapsed(&last_record_us, period_us()))
        {
            telemetry_record_t record = {
                .time_us = systime_us(),
                .voltage_v = platform_voltage_read(),
                .temp_c = platform_temp_read(),
            };

            if (record_callback != NULL)
            {
                record_callback(&record);
            }
        }
        break;
    }
}
