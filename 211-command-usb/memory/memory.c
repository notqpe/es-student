#include "memory.h"

#include <stdio.h>
#include <stdint.h>
#include "hardware/regs/addressmap.h"
#include "pico/stdlib.h"

#define SRAM_SIZE_BYTES (264 * 1024)
#define ROM_SIZE_BYTES (16 * 1024)

extern char __flash_binary_start;
extern char __flash_binary_end;
extern char __boot2_start__;
extern char __boot2_end__;
extern char __etext;
extern char __data_start__;
extern char __data_end__;
extern char __bss_start__;
extern char __bss_end__;
extern char __HeapLimit;
extern char __StackBottom;
extern char __StackTop;

static void row(const char *name, uintptr_t start, uintptr_t end)
{
    printf("%-10s 0x%08x 0x%08x %8u\n",
           name, (unsigned)start, (unsigned)end, (unsigned)(end - start));
}

void mem_info(void)
{
    uintptr_t flash_start = XIP_BASE;
    uintptr_t flash_end = XIP_BASE + PICO_FLASH_SIZE_BYTES;
    uintptr_t sram_start = SRAM_BASE;
    uintptr_t sram_end = SRAM_BASE + SRAM_SIZE_BYTES;
    uintptr_t rom_start = ROM_BASE;
    uintptr_t rom_end = ROM_BASE + ROM_SIZE_BYTES;

    uintptr_t image_start = (uintptr_t)&__flash_binary_start;
    uintptr_t image_end = (uintptr_t)&__flash_binary_end;
    uintptr_t boot2_start = (uintptr_t)&__boot2_start__;
    uintptr_t boot2_end = (uintptr_t)&__boot2_end__;
    uintptr_t text_end = (uintptr_t)&__etext;
    uintptr_t data_start = (uintptr_t)&__data_start__;
    uintptr_t data_end = (uintptr_t)&__data_end__;
    uintptr_t bss_start = (uintptr_t)&__bss_start__;
    uintptr_t bss_end = (uintptr_t)&__bss_end__;
    uintptr_t heap_end = (uintptr_t)&__HeapLimit;
    uintptr_t stack_start = (uintptr_t)&__StackBottom;
    uintptr_t stack_end = (uintptr_t)&__StackTop;

    unsigned boot2_size = (unsigned)(boot2_end - boot2_start);
    unsigned text_size = (unsigned)(text_end - boot2_end);
    unsigned data_size = (unsigned)(data_end - data_start);
    unsigned bss_size = (unsigned)(bss_end - bss_start);
    unsigned heap_size = (unsigned)(heap_end - bss_end);
    unsigned stack_size = (unsigned)(stack_end - stack_start);

    printf("area       start      end        size\n");

    row("flash", flash_start, flash_end);
    row("sram", sram_start, sram_end);
    row("rom", rom_start, rom_end);

    row("image", image_start, image_end);
    row("free", image_end, flash_end);
    row("boot2", boot2_start, boot2_end);
    row("text", boot2_end, text_end);

    row("data flash", text_end, text_end + data_size);
    row("data ram", data_start, data_end);
    row("bss", bss_start, bss_end);
    row("heap", bss_end, heap_end);
    row("stack", stack_start, stack_end);

    printf("\ntotal\n");
    printf("  %-11s %8u = boot2 %u + text %u + data %u\n",
           "flash image", (unsigned)(image_end - image_start), boot2_size, text_size, data_size);
    printf("  %-11s %8u of %u\n",
           "flash free", (unsigned)(flash_end - image_end), (unsigned)(flash_end - flash_start));
    printf("  %-11s %8u = data %u + bss %u\n",
           "ram used", data_size + bss_size, data_size, bss_size);
    printf("  %-11s %8u for heap and %u for stack\n",
           "ram free", heap_size, stack_size);
}