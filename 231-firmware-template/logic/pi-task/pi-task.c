#include "pi-task/pi-task.h"

#include "systime/systime.h"

// Член ряда стоит около 585 тактов, при 125 МГц это 4,7 мкс.
// Порция должна уложиться в 0,5 мс: 500 / 4,7 — около ста членов.
#define PI_TERMS_PER_CALL 100

static pi_state_t pi_state = PI_STATE_NOT_STARTED;
static uint32_t pi_k = 0;
static uint32_t pi_terms = 0;
static double pi_sum = 0.0;
static double pi_sign = 1.0;
static double pi_value = 0.0;
static uint64_t pi_start_us = 0;
static uint64_t pi_end_us = 0;

bool pi_task_start(uint32_t terms)
{
    if (pi_state == PI_STATE_RUNNING || terms == 0)
    {
        return false;
    }

    pi_k = 0;
    pi_terms = terms;
    pi_sum = 0.0;
    pi_sign = 1.0;
    pi_start_us = systime_us();
    pi_state = PI_STATE_RUNNING;
    return true;
}

void pi_task_handle(void)
{
    if (pi_state != PI_STATE_RUNNING)
    {
        return;
    }

    uint32_t end = pi_k + PI_TERMS_PER_CALL;

    // сумма не поместилась в 32 бита или ушла за последний член:
    // концом порции станет последний член
    if (end < pi_k || end > pi_terms)
    {
        end = pi_terms;
    }

    for (uint32_t k = pi_k; k != end; k++)
    {
        pi_sum += pi_sign / (2.0 * k + 1.0);
        pi_sign = -pi_sign;
    }

    pi_k = end;

    if (pi_k == pi_terms)
    {
        pi_end_us = systime_us();
        pi_value = pi_sum * 4.0;
        pi_state = PI_STATE_DONE;
    }
}

pi_state_t pi_task_get_state(void)
{
    return pi_state;
}

uint32_t pi_task_get_terms(void)
{
    return pi_terms;
}

bool pi_task_get_result(double *pi, uint32_t *time_ms)
{
    if (pi_state != PI_STATE_DONE)
    {
        return false;
    }

    *pi = pi_value;
    *time_ms = (uint32_t)((pi_end_us - pi_start_us) / 1000);
    return true;
}
