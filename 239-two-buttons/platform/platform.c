#include "platform/platform.h"

#include "pico/stdlib.h"
#include "hardware/gpio.h"

#define LED_PIN 25

// выводы кнопок в порядке platform_button_t
static const uint buttons_pins[PLATFORM_BUTTON_COUNT] = { 15, 14 };

void platform_init(void)
{
    stdio_init_all();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    for (uint i = 0; i < PLATFORM_BUTTON_COUNT; i++)
    {
        gpio_init(buttons_pins[i]);
        gpio_set_dir(buttons_pins[i], GPIO_IN);
        gpio_pull_up(buttons_pins[i]);
    }
}

void platform_led_set(bool on)
{
    gpio_put(LED_PIN, on);
}

bool platform_button_read(platform_button_t button)
{
    // нажатая кнопка замыкает вывод на землю и даёт ноль
    return !gpio_get(buttons_pins[button]);
}
