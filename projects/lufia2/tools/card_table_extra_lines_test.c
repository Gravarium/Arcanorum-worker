#include "core/cpu_internal.h"
#include "lufia2/card_table.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/menu/card_table_line_selection.c"

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    TEST_LINE_LAYOUT = WRAM | ((WRAM_CARD_GAME_HAND_WINS - 3u) & 0xffffu),
    DP_ATTRIBUTES = WRAM | 0x04u,
    DP_WIDTH = WRAM | 0x00u,
    DP_ORIGIN = WRAM | 0x02u,
    DP_ROWS = WRAM | 0x06u,
    EXPECTED_CALLS = 3u
};

typedef struct Bus { uint8_t *bytes; } Bus;

typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    unsigned bad;
} ChildState;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) &&
        offset < 0x2000u)
        return WRAM + offset;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static void Store16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static uint16_t Load16(const Bus *bus, uint32_t address) {
    return (uint16_t)((uint16_t)bus->bytes[address] |
                      ((uint16_t)bus->bytes[address + 1u] << 8));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    const unsigned index = child->calls++;
    const uint16_t expected_x = (uint16_t)(24u + index * 4u);
    const uint16_t expected_y = (uint16_t)(3u - index);
    const uint16_t expected_width = (uint16_t)(0x100u + index);
    const uint16_t expected_origin = (uint16_t)(0x200u + index);
    if (index >= EXPECTED_CALLS || target != 0x84f105u ||
        site != 0x84e32du || frame_size != 2u || cpu->x != expected_x ||
        cpu->y != expected_y || cpu->program_bank != 0x84u ||
        cpu->data_bank != 0x7eu || cpu->accumulator_is_8_bit ||
        cpu->index_is_8_bit || cpu->stack < frame_size ||
        Load16((const Bus *)child->memory->context, DP_WIDTH) != expected_width ||
        Load16((const Bus *)child->memory->context, DP_ORIGIN) != expected_origin ||
        Load16((const Bus *)child->memory->context, DP_ROWS) != 3u ||
        Load16((const Bus *)child->memory->context, DP_ATTRIBUTES) != 0x0c00u) {
        child->bad = 1u;
        return 0u;
    }
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    cpu->program_bank = (uint8_t)(site >> 16);
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned index = 0u; index < 3u; ++index) {
        Store16(&bus, TEST_LINE_LAYOUT + (20u + index * 4u),
                (uint16_t)(0x100u + index));
        Store16(&bus, TEST_LINE_LAYOUT + (22u + index * 4u),
                (uint16_t)(0x200u + index));
    }
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    ChildState child = {&memory, 0u, 0u};
    const Lufia2ExecutionResult result = Lufia2CardTableMarkExtraLines(
        &memory, &cpu, Child, &child);
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x84e333u && child.calls == EXPECTED_CALLS && !child.bad &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x84u &&
        cpu.data_bank == 0x7eu && cpu.x == 32u && cpu.y == 0u &&
        !cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    free(bus.bytes);
    if (!okay) {
        fprintf(stderr,
                "extra line marks mismatch: flow=%u pc=$%06X calls=%u bad=%u "
                "X=$%04X Y=$%04X stack=$%04X\n",
                result.flow, result.pc, child.calls, child.bad, cpu.x, cpu.y,
                cpu.stack);
        return 1;
    }
    printf("card-table extra-line marks: passed (three ordered rectangles, layout operands, child frames)\n");
    return 0;
}
