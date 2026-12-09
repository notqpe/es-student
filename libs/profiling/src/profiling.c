#include "profiling/profiling.h"

#include <stddef.h>
#include "systime/systime.h"

typedef struct
{
    const char *name;
    uint32_t start_us;
    uint32_t count;
    uint32_t sum_us;
    uint32_t max_us;
} stopwatch_t;

static stopwatch_t stopwatches[PROFILING_STOPWATCH_COUNT];

void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id >= PROFILING_STOPWATCH_COUNT)
    {
        return;
    }

    stopwatches[id].name = name;
    stopwatches[id].start_us = 0;
    stopwatches[id].count = 0;
    stopwatches[id].sum_us = 0;
    stopwatches[id].max_us = 0;
}

#if PROFILING_ENABLED
void profiling_start(uint32_t id)
{
    if (id >= PROFILING_STOPWATCH_COUNT)
    {
        return;
    }

    stopwatches[id].start_us = (uint32_t)systime_us();
}

void profiling_stop(uint32_t id)
{
    if (id >= PROFILING_STOPWATCH_COUNT)
    {
        return;
    }

    stopwatch_t *stopwatch = &stopwatches[id];
    uint32_t elapsed_us = (uint32_t)systime_us() - stopwatch->start_us;

    stopwatch->count++;
    stopwatch->sum_us += elapsed_us;

    if (elapsed_us > stopwatch->max_us)
    {
        stopwatch->max_us = elapsed_us;
    }
}
#endif

bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id >= PROFILING_STOPWATCH_COUNT || stopwatches[id].name == NULL)
    {
        return false;
    }

    const stopwatch_t *stopwatch = &stopwatches[id];

    result->name = stopwatch->name;
    result->count = stopwatch->count;
    result->mean_us = stopwatch->count > 0 ? (float)stopwatch->sum_us / (float)stopwatch->count : 0.0f;
    result->max_us = stopwatch->max_us;
    return true;
}

void profiling_reset(void)
{
    for (uint32_t id = 0; id < PROFILING_STOPWATCH_COUNT; id++)
    {
        stopwatches[id].count = 0;
        stopwatches[id].sum_us = 0;
        stopwatches[id].max_us = 0;
    }
}
