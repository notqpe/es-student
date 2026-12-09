#include "button-task/button-task.h"

#include <stddef.h>
#include "systime/systime.h"

#define BUTTON_DEBOUNCE_US (20 * 1000)

// порог долгого нажатия: 1 с
#define BUTTON_LONG_PRESS_US (1000 * 1000)

typedef enum {
    BUTTON_STATE_RELEASED,
    BUTTON_STATE_PRESS_PENDING,
    BUTTON_STATE_PRESSED,
    BUTTON_STATE_RELEASE_PENDING,
} button_state_t;

// независимая машина одной кнопки
typedef struct
{
    button_state_t state;
    uint64_t changed_us;
    uint64_t pressed_us;
    uint32_t press_count;
    bool long_reported;
    button_task_callback_t on_press;
    button_task_callback_t on_long_press;
} button_t;

static button_t buttons[PLATFORM_BUTTON_COUNT];

void button_task_init(platform_button_t button,
                      button_task_callback_t on_press,
                      button_task_callback_t on_long_press)
{
    if (button >= PLATFORM_BUTTON_COUNT)
    {
        return;
    }

    buttons[button].state = BUTTON_STATE_RELEASED;
    buttons[button].changed_us = 0;
    buttons[button].pressed_us = 0;
    buttons[button].press_count = 0;
    buttons[button].long_reported = false;
    buttons[button].on_press = on_press;
    buttons[button].on_long_press = on_long_press;
}

static void button_handle(platform_button_t id)
{
    button_t *button = &buttons[id];
    bool pressed = platform_button_read(id);
    uint64_t now_us = systime_us();

    switch (button->state)
    {
    case BUTTON_STATE_RELEASED:
        if (pressed)
        {
            button->changed_us = now_us;
            button->state = BUTTON_STATE_PRESS_PENDING;
        }
        break;

    case BUTTON_STATE_PRESS_PENDING:
        if (!pressed)
        {
            // это был дребезг или помеха
            button->state = BUTTON_STATE_RELEASED;
        }
        else if (now_us - button->changed_us >= BUTTON_DEBOUNCE_US)
        {
            button->state = BUTTON_STATE_PRESSED;
            button->press_count++;
            button->pressed_us = now_us;
            button->long_reported = false;

            // без долгого действия о нажатии сообщают сразу
            if (button->on_long_press == NULL && button->on_press != NULL)
            {
                button->on_press();
            }
        }
        break;

    case BUTTON_STATE_PRESSED:
        if (!pressed)
        {
            button->changed_us = now_us;
            button->state = BUTTON_STATE_RELEASE_PENDING;
        }
        else if (button->on_long_press != NULL
                 && !button->long_reported
                 && now_us - button->pressed_us >= BUTTON_LONG_PRESS_US)
        {
            // о долгом нажатии сообщают один раз
            button->long_reported = true;
            button->on_long_press();
        }
        break;

    case BUTTON_STATE_RELEASE_PENDING:
        if (pressed)
        {
            button->state = BUTTON_STATE_PRESSED;
        }
        else if (now_us - button->changed_us >= BUTTON_DEBOUNCE_US)
        {
            button->state = BUTTON_STATE_RELEASED;

            // с долгим действием о коротком нажатии сообщают при отпускании,
            // если о долгом не сообщали
            if (button->on_long_press != NULL && !button->long_reported && button->on_press != NULL)
            {
                button->on_press();
            }
        }
        break;
    }
}

void button_task_handle(void)
{
    for (platform_button_t id = 0; id < PLATFORM_BUTTON_COUNT; id++)
    {
        button_handle(id);
    }
}

bool button_task_is_pressed(platform_button_t button)
{
    if (button >= PLATFORM_BUTTON_COUNT)
    {
        return false;
    }

    return buttons[button].state == BUTTON_STATE_PRESSED
        || buttons[button].state == BUTTON_STATE_RELEASE_PENDING;
}

uint32_t button_task_get_press_count(platform_button_t button)
{
    if (button >= PLATFORM_BUTTON_COUNT)
    {
        return 0;
    }

    return buttons[button].press_count;
}
