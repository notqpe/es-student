#include "stdio-text-protocol/stdio-text-protocol.h"

#include <stddef.h>
#include <stdio.h>
#include "pico/stdlib.h"

static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint32_t line_length = 0;
static bool line_overflow = false;
static command_t command;

static void line_reset(void)
{
    line_length = 0;
    line_overflow = false;
}

// Делит строку на слова на месте: пробелы заменяются нулевыми символами,
// в команду записываются указатели на начала слов.
// Возвращает false, если в строке нет ни одного слова.
static bool line_split(void)
{
    command.name = NULL;
    command.argc = 0;
    command.truncated = line_overflow;

    for (uint32_t i = 0; i < STDIO_TEXT_PROTOCOL_MAX_ARGS; i++)
    {
        command.argv[i] = NULL;
    }

    uint32_t i = 0;

    while (i < line_length)
    {
        if (line[i] == ' ' || line[i] == '\t')
        {
            line[i] = '\0';
            i++;
            continue;
        }

        const char *word = &line[i];

        while (i < line_length && line[i] != ' ' && line[i] != '\t')
        {
            i++;
        }

        if (command.name == NULL)
        {
            command.name = word;
        }
        else if (command.argc < STDIO_TEXT_PROTOCOL_MAX_ARGS)
        {
            command.argv[command.argc] = word;
            command.argc++;
        }
        else
        {
            command.truncated = true;
        }
    }

    return command.name != NULL;
}

void stdio_text_protocol_init(void)
{
    line_reset();
}

const command_t *stdio_text_protocol_handle(void)
{
    int symbol = getchar_timeout_us(0);

    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }

    if (symbol == '\r' || symbol == '\n')
    {
        if (line_length == 0 && !line_overflow)
        {
            return NULL;
        }

        putchar('\n');
        line[line_length] = '\0';

        bool has_command = line_split();
        line_length = 0;
        line_overflow = false;

        return has_command ? &command : NULL;
    }

    if (symbol == 0x08 || symbol == 0x7f)
    {
        if (line_length > 0 && !line_overflow)
        {
            line_length--;
            printf("\b \b");
        }

        return NULL;
    }

    if (symbol >= 0x20 && symbol < 0x7f)
    {
        if (line_length + 1 < STDIO_TEXT_PROTOCOL_LINE_SIZE)
        {
            line[line_length] = (char)symbol;
            line_length++;
            putchar(symbol);
        }
        else
        {
            line_overflow = true;
        }
    }

    return NULL;
}
