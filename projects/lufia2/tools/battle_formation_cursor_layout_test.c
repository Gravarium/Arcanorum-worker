#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_commands.c"

enum { BUS_SIZE = 1 << 24, DIRECTIONS = 4u, BUTTON_DP_HIGH = 0x7e0000u + DP_BUTTONS_HELD + 1u,
       CURSOR_DP = 0x7e0026u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    if ((address >> 16) == 0u && address < 0x2000u)
        return 0x7e0000u | address;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[Canonical(address)] = value;
}

static uint32_t WramAddress7e(uint16_t address) {
    return 0x7e0000u | address;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (uint8_t direction = 0u; direction < DIRECTIONS; ++direction) {
        Lufia2CpuState cpu = {0};
        const uint16_t cursor_offset = (uint16_t)(0x40u + direction * 4u);
        const uint8_t layout_byte = (uint8_t)(0x20u + direction);
        const uint8_t layout_next = (uint8_t)(0x90u + direction);
        const uint8_t layout_after = (uint8_t)(0xc0u + direction);
        const uint32_t cursor_table = WramAddress7e((uint16_t)(FORMATION_CURSOR_POSITIONS + direction));
        bus.bytes[BUTTON_DP_HIGH] = (uint8_t)((direction << 2) | 0xf0u);
        bus.bytes[cursor_table] = (uint8_t)cursor_offset;
        bus.bytes[cursor_table + 1u] = (uint8_t)(cursor_offset >> 8);
        bus.bytes[FORMATION_LAYOUT + cursor_offset] = layout_byte;
        bus.bytes[FORMATION_LAYOUT + cursor_offset + 1u] = layout_next;
        bus.bytes[FORMATION_LAYOUT + cursor_offset + 2u] = layout_after;
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;

        FormationLoadCursorLayout(&memory, &cpu);
        if (cpu.y != direction || cpu.x != cursor_offset ||
            bus.bytes[0x7e0000u] != (uint8_t)(layout_byte - 8u) ||
            bus.bytes[0x7e0008u] != layout_next ||
            bus.bytes[0x7e0009u] != layout_after ||
            bus.bytes[CURSOR_DP + 1u] != (uint8_t)(cursor_offset >> 8) ||
            cpu.stack != 0x1ff0u) {
            fprintf(stderr, "cursor layout direction %u mismatch: X=$%04X Y=$%04X S=$%04X DP26=$%04X DP0/8/9=$%02X/$%02X/$%02X\n",
                    direction, cpu.x, cpu.y, cpu.stack, (unsigned)(bus.bytes[CURSOR_DP] |
                    ((uint16_t)bus.bytes[CURSOR_DP + 1u] << 8)),
                    bus.bytes[0x7e0000u], bus.bytes[0x7e0008u], bus.bytes[0x7e0009u]);
            free(bus.bytes);
            return 1;
        }
    }
    free(bus.bytes);
    puts("battle formation cursor layout: all four direction selectors passed (button mask, cursor offset, layout bytes)");
    return 0;
}
