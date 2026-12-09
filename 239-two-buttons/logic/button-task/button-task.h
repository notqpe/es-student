#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "platform/platform.h"

// функция, которую задача вызывает при нажатии
typedef void (*button_task_callback_t)(void);

// Кнопки адресуются номером из platform_button_t, как секундомеры.
//
// on_press — короткое нажатие. Если у кнопки есть долгое действие, о коротком
// нажатии сообщают при отпускании, иначе сразу при нажатии.
// on_long_press — долгое нажатие: удержание дольше секунды, сообщают один раз,
// пока кнопку держат. NULL — у кнопки долгого действия нет.
void button_task_init(platform_button_t button,
                      button_task_callback_t on_press,
                      button_task_callback_t on_long_press);

// Обходит все кнопки платы.
void button_task_handle(void);

// Кнопка считается нажатой, пока отпускание не подтвердилось.
bool button_task_is_pressed(platform_button_t button);
uint32_t button_task_get_press_count(platform_button_t button);
