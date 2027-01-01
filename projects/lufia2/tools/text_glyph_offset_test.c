#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_state_commands.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, SCRIPT_BANK = 0x09b9u,
       OPERAND_ADDRESS = 0x808100u, TEST_HANDLER_GLYPH_OFFSET = 0xb7efu };
typedef struct Bus {
    uint8_t *bytes;
    uint8_t mode7_a_low;
    uint8_t mode7_a_high;
    uint8_t mode7_b;
    unsigned mode7_a_writes;
} Bus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if ((bank == 0u || bank == 0x80u) && offset == SNES_MPYL)
        return (uint8_t)((uint16_t)((uint16_t)(bus->mode7_a_low | ((uint16_t)bus->mode7_a_high << 8)) * bus->mode7_b));
    if ((bank == 0u || bank == 0x80u) && offset == SNES_MPYL + 1u)
        return (uint8_t)(((uint16_t)(bus->mode7_a_low | ((uint16_t)bus->mode7_a_high << 8)) * bus->mode7_b) >> 8);
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (bank == 0u || bank == 0x80u) {
        if (offset == SNES_M7A) {
            if (bus->mode7_a_writes == 0u) bus->mode7_a_low = value;
            else bus->mode7_a_high = value;
            ++bus->mode7_a_writes;
        } else if (offset == SNES_M7B) bus->mode7_b = value;
    }
    bus->bytes[Canonical(address)] = value;
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned selector = 0u; selector < 256u; ++selector) {
        for (unsigned operand = 0u; operand < 256u; ++operand) {
            bus.mode7_a_low = 0u;
            bus.mode7_a_high = 0u;
            bus.mode7_b = 0u;
            bus.mode7_a_writes = 0u;
            bus.bytes[WRAM + SCRIPT_BANK] = 0x80u;
            bus.bytes[OPERAND_ADDRESS] = (uint8_t)selector;
            bus.bytes[OPERAND_ADDRESS + 1u] = (uint8_t)operand;
            bus.bytes[WRAM + TEXT_TYPING_SOUND] = 0xadu;
            bus.bytes[WRAM + TEXT_GLYPH_OFFSET - 1u] = 0x6bu;
            bus.bytes[WRAM + TEXT_GLYPH_OFFSET + 2u] = 0xc3u;

            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x80u;
            cpu.data_bank = 0x80u;
            cpu.stack = 0x1ff0u;
            cpu.y = 0x8100u;
            cpu.x = 0x2468u;
            cpu.accumulator_is_8_bit = 1u;
            const bool handled = Lufia2TextExecuteStateCommand(
                &memory, &cpu, TEST_HANDLER_GLYPH_OFFSET);
            const uint16_t expected = (uint16_t)(((selector * 2u) & 0xffu) + operand * 0x40u);
            if (!handled || Read16(&bus, WRAM + TEXT_GLYPH_OFFSET) != expected ||
                bus.bytes[WRAM + TEXT_TYPING_SOUND] != 0u ||
                bus.bytes[WRAM + TEXT_GLYPH_OFFSET - 1u] != 0x6bu ||
                bus.bytes[WRAM + TEXT_GLYPH_OFFSET + 2u] != 0xc3u ||
                bus.mode7_a_low != operand || bus.mode7_a_high != 0u ||
                bus.mode7_b != 0x40u || bus.mode7_a_writes != 2u ||
                cpu.y != 0x8102u || cpu.x != 0x2468u || cpu.stack != 0x1ff0u ||
                cpu.program_bank != 0x80u || cpu.data_bank != 0x80u ||
                !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.direct_page) {
                fprintf(stderr, "glyph-offset selector=$%02X operand=$%02X got=$%04X expected=$%04X Y=$%04X S=$%04X\n",
                    selector, operand, Read16(&bus, WRAM + TEXT_GLYPH_OFFSET), expected,
                    cpu.y, cpu.stack);
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    free(bus.bytes);
    printf("text glyph-offset command: %u selector/operand pairs passed (mode-7 multiply stub, scaled sum, sound clear, cursor and CPU return)\n", checks);
    return 0;
}
