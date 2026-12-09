#pragma once

#include <stdint.h>
#include "stdio-text-protocol/stdio-text-protocol.h"

// Внутренний заголовок модуля api: его подключают только api.c и api-callbacks.c.

typedef void (*api_callback_t)(const command_t *command);

typedef struct
{
    const char *name;
    const char *help;
    api_callback_t callback;
} api_command_t;

// таблица команд прибора, определена в api-callbacks.c
extern const api_command_t api_commands[];
extern const uint32_t api_command_count;
