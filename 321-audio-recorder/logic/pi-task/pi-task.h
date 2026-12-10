#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PI_STATE_NOT_STARTED,
    PI_STATE_RUNNING,
    PI_STATE_DONE,
} pi_state_t;

// Запускает расчёт. Возвращает false, пока предыдущий расчёт не закончен,
// и при нуле членов.
bool pi_task_start(uint32_t terms);

// Считает одну порцию членов ряда. Вызывается из суперцикла.
void pi_task_handle(void);

pi_state_t pi_task_get_state(void);
uint32_t pi_task_get_terms(void);

// Отдаёт значение π и время расчёта. Возвращает false, если расчёт не закончен.
bool pi_task_get_result(double *pi, uint32_t *time_ms);
