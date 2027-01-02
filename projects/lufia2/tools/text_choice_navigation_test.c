#include "core/cpu_internal.h"
#include "core/joypad.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_engine.c"

enum { BUS_SIZE = 1u << 24, WRAM = 0x7e0000u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static int Check(int condition, const char *label) {
    if (condition) return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

static int RunMove(uint8_t start, uint8_t count, uint8_t input, uint8_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x9001u;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[WRAM + TEXT_WINDOW_STATE] = 0x02u;
    bus.bytes[WRAM + TEXT_CHOICE_INDEX] = start;
    bus.bytes[WRAM + TEXT_CHOICE_COUNT] = count;
    bus.bytes[TEXT_WINDOW_ROW_ORIGIN] = 0x20u;
    bus.bytes[TEXT_WINDOW_ROW_ORIGIN + 1u] = 0x01u;
    bus.bytes[WRAM + TEXT_SCRIPT_POINTER] = 0x02u;
    bus.bytes[WRAM + TEXT_SCRIPT_POINTER + 1u] = 0x90u;
    bus.bytes[WRAM + TEXT_SCRIPT_BANK] = 0x87u;
    bus.bytes[WRAM + DP_BUTTONS_HELD + JOYPAD_HIGH_BYTE] = input;
    bus.bytes[WRAM + DP_BUTTONS_PRESSED + JOYPAD_HIGH_BYTE] = input;

    const unsigned flow = TextOpChoice(&memory, &cpu);
    const uint16_t old_row = (uint16_t)(0x0120u + start * 0x80u);
    const uint16_t new_row = (uint16_t)(0x0120u + expected * 0x80u);
    const int ok =
        Check(flow == TEXT_OPCODE_EXIT, "navigation keeps the choice opcode active") &&
        Check(bus.bytes[WRAM + TEXT_CHOICE_INDEX] == expected,
              "navigation updates wrapped choice index") &&
        Check(bus.bytes[0x7e3040u + old_row] == 0xdau &&
              bus.bytes[0x7e3041u + old_row] == 0x20u &&
              bus.bytes[0x7e3080u + old_row] == 0xdau &&
              bus.bytes[0x7e3081u + old_row] == 0x20u,
              "old choice cursor tiles are erased") &&
        Check(bus.bytes[0x7e3040u + new_row] == 0xdcu &&
              bus.bytes[0x7e3041u + new_row] == 0x20u &&
              bus.bytes[0x7e3080u + new_row] == 0xdeu &&
              bus.bytes[0x7e3081u + new_row] == 0x20u,
              "new choice cursor tiles are drawn") &&
        Check(cpu.y == 0x9000u && cpu.program_bank == 0x80u &&
              cpu.data_bank == 0x7eu && cpu.stack == 0x1ff0u,
              "choice navigation restores cursor and caller state");
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned checks = 0u;
    if (!RunMove(0u, 4u, JOY_HIGH_UP, 3u) ||
        !RunMove(3u, 4u, JOY_HIGH_DOWN, 0u) ||
        !RunMove(1u, 4u, JOY_HIGH_DOWN, 2u) ||
        !RunMove(2u, 4u, JOY_HIGH_UP | JOY_HIGH_DOWN, 1u))
        return 1;
    checks = 20u;
    printf("text choice navigation: %u checks passed (up/down movement, wraparound, cursor tile erase/draw, caller state)\n",
           checks);
    return 0;
}
