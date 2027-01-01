#include "core/cpu_internal.h"
#include "field/event_script_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, WRAM_BANK = 0x7e0000u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if (address == 0x004203u) {
        const uint16_t product = (uint16_t)bus->bytes[0x004202u] * value;
        bus->bytes[0x004216u] = (uint8_t)product;
        bus->bytes[0x004217u] = (uint8_t)(product >> 8);
    }
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static int RunDirection(uint8_t direction, uint8_t expected_x, uint8_t expected_y,
                        uint16_t expected_cell) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    Write(&bus, WRAM_FIELD_SECTION_WIDTH, 16u);
    Write16(&bus, WRAM_FIELD_LAYER_TABLE_OFFSET, 0u);
    Write16(&bus, WRAM_FIELD_LAYER_CELL_BASE, 0u);
    Write(&bus, 0x7f0001u, 0u);
    static const uint16_t direction_targets[4] = {
        0xfb22u, 0xfb25u, 0xfb28u, 0xfb2bu,
    };
    for (uint8_t i = 0u; i < 4u; ++i)
        Write16(&bus, 0x83fb1au + 2u * i, direction_targets[i]);
    Write(&bus, EVENT_PUSH_OBJECT_INDEX, 0u);
    Write(&bus, WRAM_FIELD_PENDING_RECORD_X, 4u);
    Write(&bus, WRAM_FIELD_PENDING_RECORD_Y, 5u);
    Write(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD, 0x11u);
    Write(&bus, 0x23u, direction);
    Write(&bus, 0x22u, 3u);

    /* Map attribute $80 takes the source's early allow path for all probes. */
    for (uint16_t cell = 0u; cell < 256u; ++cell)
        Write(&bus, WRAM_FIELD_MAP_ATTRIBUTES + cell, 0x80u);
    Write(&bus, WRAM_BANK | WRAM_ACTOR_STATE, 0x04u);
    Write(&bus, WRAM_BANK | WRAM_UNK_7E05D2, 0xffu);

    const Lufia2ExecutionResult result =
        Lufia2FieldPushPendingObject(&memory, &cpu);
    const uint8_t actor = Read(&bus, DP_ACTOR_SLOT);
    const uint8_t tile_x = Read(&bus, WRAM_BANK | WRAM_ACTOR_TILE_X);
    const uint8_t tile_y = Read(&bus, WRAM_BANK | WRAM_ACTOR_TILE_Y);
    const int claimed = actor == 0u &&
        Read(&bus, WRAM_FIELD_CLAIMED_ACTOR_IDS) == 0u &&
        Read(&bus, WRAM_BANK | WRAM_ACTOR_STATE) == 0xa2u &&
        Read(&bus, WRAM_BANK | WRAM_ACTOR_FLAGS) == 0u &&
        Read(&bus, WRAM_BANK | WRAM_UNK_7E05D2) == 0xfeu &&
        tile_x == 4u && tile_y == 5u &&
        Read(&bus, WRAM_UNK_7FE216) == 1u &&
        Read(&bus, WRAM_FIELD_MAP_ATTRIBUTES + expected_cell) == 0x88u &&
        Read(&bus, DP_PROBE_X) == expected_x &&
        Read(&bus, DP_PROBE_Y) == expected_y &&
        result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80dd85u;
    const int cpu_ok = cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    if (!claimed || !cpu_ok) {
        fprintf(stderr,
            "allowed push: flow=%u pc=$%06X actor=%u claimed=%u state=$%02X flags=$%02X reserve=$%02X tile=%u,%u attr=$%02X stack=$%04X DB=$%02X\n",
            result.flow, result.pc, actor, Read(&bus, WRAM_FIELD_CLAIMED_ACTOR_IDS),
            Read(&bus, WRAM_BANK | WRAM_ACTOR_STATE),
            Read(&bus, WRAM_BANK | WRAM_ACTOR_FLAGS),
            Read(&bus, WRAM_BANK | WRAM_UNK_7E05D2), tile_x, tile_y,
            Read(&bus, WRAM_FIELD_MAP_ATTRIBUTES + expected_cell), cpu.stack, cpu.data_bank);
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    return 1;
}

int main(void) {
    static const uint8_t directions[4] = {0u, 2u, 4u, 6u};
    static const uint8_t expected_x[4] = {4u, 3u, 4u, 5u};
    static const uint8_t expected_y[4] = {6u, 5u, 4u, 5u};
    static const uint16_t expected_cell[4] = {100u, 83u, 68u, 85u};
    for (uint8_t i = 0u; i < 4u; ++i) {
        if (!RunDirection(directions[i], expected_x[i], expected_y[i], expected_cell[i]))
            return 1;
    }
    puts("allowed push: 4 actual-source directions claimed actor 0, moved it to the source tile, marked each destination, and returned at $80:DD85");
    return 0;
}
