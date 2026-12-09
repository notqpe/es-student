#include "led-task/led-task.h"

#include "platform/platform.h"
#include "systime/systime.h"

#define LED_DEFAULT_PERIOD_MS 1000

static led_state_t led_state = LED_STATE_OFF;
static uint32_t led_period_ms = LED_DEFAULT_PERIOD_MS;
static uint64_t last_toggle_us = 0;
static bool led_level = false;

static void led_write(bool on)
{
    led_level = on;
    platform_led_set(on);
}

// полупериод мигания в микросекундах
static uint64_t half_period_us(void)
{
    return (uint64_t)led_period_ms * 500;
}

void led_task_init(void)
{
    led_period_ms = LED_DEFAULT_PERIOD_MS;
    led_task_set_state(LED_STATE_BLINK);
}

void led_task_set_state(led_state_t state)
{
    led_state = state;

    switch (led_state)
    {
    case LED_STATE_OFF:
        led_write(false);
        break;

    case LED_STATE_ON:
        led_write(true);
        break;

    case LED_STATE_BLINK:
        // метка в прошлом: первое переключение случится сразу
        last_toggle_us = systime_us() - half_period_us();
        break;
    }
}

led_state_t led_task_get_state(void)
{
    return led_state;
}

void led_task_next_state(void)
{
    switch (led_state)
    {
    case LED_STATE_OFF:
        led_task_set_state(LED_STATE_ON);
        break;

    case LED_STATE_ON:
        led_task_set_state(LED_STATE_BLINK);
        break;

    case LED_STATE_BLINK:
        led_task_set_state(LED_STATE_OFF);
        break;
    }
}

void led_task_blink(void)
{
    led_task_set_state(LED_STATE_BLINK);
}

void led_task_next_period(void)
{
    static const uint32_t periods_ms[] = { 250, 500, 1000 };
    static const uint32_t periods_count = sizeof(periods_ms) / sizeof(periods_ms[0]);

    // первый период круга, который больше текущего; после последнего — снова первый
    uint32_t next_ms = periods_ms[0];

    for (uint32_t i = 0; i < periods_count; i++)
    {
        if (periods_ms[i] > led_period_ms)
        {
            next_ms = periods_ms[i];
            break;
        }
    }

    led_task_set_period_ms(next_ms);
}

bool led_task_set_period_ms(uint32_t period_ms)
{
    if (period_ms == 0)
    {
        return false;
    }

    led_period_ms = period_ms;
    return true;
}

uint32_t led_task_get_period_ms(void)
{
    return led_period_ms;
}

void led_task_handle(void)
{
    switch (led_state)
    {
    case LED_STATE_OFF:
    case LED_STATE_ON:
        break;

    case LED_STATE_BLINK:
        if (systime_period_elapsed(&last_toggle_us, half_period_us()))
        {
            led_write(!led_level);
        }
        break;
    }
}
