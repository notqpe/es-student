#include "platform/platform.h"

#include <stdint.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"

#define LED_PIN 25
#define BUTTON_PIN 15

// вывод, через резистор заряжающий конденсатор RC-цепи
#define CHARGE_PIN 22

// вход АЦП: вывод GP26, канал 0
#define ADC_PIN 26
#define ADC_CHANNEL 0

// опорное напряжение АЦП на плате Pico и число уровней 12-разрядного кода
#define ADC_VREF_V 3.3f
#define ADC_LEVELS 4096

// встроенный датчик температуры — канал 4
#define ADC_TEMP_CHANNEL 4

// по RP2040 Datasheet, 4.9.5: при 27 °C на датчике 0,706 В, и падает на 1,721 мВ на градус
#define TEMP_SENSOR_V_AT_27C 0.706f
#define TEMP_SENSOR_V_PER_C 0.001721f

// число отсчётов для усреднения температуры
#define TEMP_SAMPLES 16

void platform_init(void)
{
    stdio_init_all();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);

    // конденсатор остаётся разряженным, пока заряд не включат
    gpio_init(CHARGE_PIN);
    gpio_set_dir(CHARGE_PIN, GPIO_OUT);
    gpio_put(CHARGE_PIN, false);

    adc_init();
    adc_gpio_init(ADC_PIN);

    // питание датчика температуры включается отдельно
    adc_set_temp_sensor_enabled(true);
}

void platform_led_set(bool on)
{
    gpio_put(LED_PIN, on);
}

static repeating_timer_t blink_timer;
static bool blink_running;
static volatile bool blink_on;
static volatile uint32_t blink_toggles;

// обработчик будильника индикатора
static bool on_blink(repeating_timer_t *timer)
{
    (void)timer;
    blink_on = !blink_on;
    gpio_put(LED_PIN, blink_on);
    blink_toggles++;

    // true — вызвать снова через тот же период
    return true;
}

bool platform_blink_start(uint32_t period_ms)
{
    if (period_ms < 10 || period_ms > 60000)
    {
        return false;
    }

    platform_blink_stop();
    blink_toggles = 0;

    // минус перед периодом — отсчитывать от начала прошлого вызова
    blink_running = add_repeating_timer_ms(-(int32_t)period_ms, on_blink, NULL, &blink_timer);
    return blink_running;
}

uint32_t platform_blink_stop(void)
{
    if (blink_running)
    {
        cancel_repeating_timer(&blink_timer);
        blink_running = false;
    }

    blink_on = false;
    gpio_put(LED_PIN, 0);
    return blink_toggles;
}

void platform_charge_set(bool on)
{
    gpio_put(CHARGE_PIN, on);
}

bool platform_button_read(void)
{
    // нажатая кнопка замыкает вывод на землю и даёт ноль
    return !gpio_get(BUTTON_PIN);
}

float platform_voltage_read(void)
{
    adc_select_input(ADC_CHANNEL);
    return adc_read() * ADC_VREF_V / ADC_LEVELS;
}

float platform_temp_read(void)
{
    adc_select_input(ADC_TEMP_CHANNEL);

    // после переключения канала датчик с большим сопротивлением не успевает
    // установиться: первый отсчёт выбрасываем
    adc_read();

    // один отсчёт шумит на несколько градусов, поэтому усредняем
    uint32_t sum = 0;
    for (int i = 0; i < TEMP_SAMPLES; i++) {
        sum += adc_read();
    }
    float volts = (float)sum / TEMP_SAMPLES * ADC_VREF_V / ADC_LEVELS;

    return 27.0f - (volts - TEMP_SENSOR_V_AT_27C) / TEMP_SENSOR_V_PER_C;
}
