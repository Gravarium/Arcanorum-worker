#include "field/event_script_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24 };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static void SeedArea(Bus *bus, uint8_t selector,
                     uint8_t source_x, uint8_t source_y,
                     uint8_t end_x, uint8_t end_y) {
    if (selector == 0xfbu) {
        Write(bus, DP_ACTOR_SLOT, 0u);
        Write(bus, EVENT_SLOT_X, source_x);
        Write(bus, EVENT_SLOT_Y, source_y);
    } else {
        const unsigned index = (unsigned)(selector - 0xe0u);
        Write(bus, WRAM_FIELD_EVENT_POINT_X + index, source_x);
        Write(bus, WRAM_FIELD_EVENT_POINT_Y + index, source_y);
        Write(bus, EVENT_POINT_D223 + index, end_x);
        Write(bus, EVENT_POINT_D263 + index, end_y);
    }
    Write(bus, WRAM_FIELD_OBJECT_WIDTH, 0x5au);
    Write(bus, WRAM_FIELD_OBJECT_HEIGHT, 0x6bu);
    Write(bus, WRAM_FIELD_SELECTED_OBJECT_RECORD_ID, 0xb6u);
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t selector,
                   uint8_t source_x, uint8_t source_y,
                   uint8_t end_x, uint8_t end_y,
                   uint8_t expected_width, uint8_t expected_height,
                   const char *name) {
    memset(bus->bytes, 0, BUS_SIZE);
    SeedArea(bus, selector, source_x, source_y, end_x, end_y);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7fu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = selector;
    const Lufia2ExecutionResult result = Lufia2FieldReadObjectRegionArea(memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80ce9fu && cpu.program_bank == 0x80u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        Read(bus, WRAM_FIELD_OBJECT_SOURCE_X) == source_x &&
        Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y) == source_y &&
        Read(bus, WRAM_FIELD_OBJECT_WIDTH) == expected_width &&
        Read(bus, WRAM_FIELD_OBJECT_HEIGHT) == expected_height &&
        Read(bus, WRAM_FIELD_SELECTED_OBJECT_RECORD_ID) == 0xb6u;
    if (!ok)
        fprintf(stderr,
            "%s: flow=%u PC=$%06X S=$%04X start=$%02X/$%02X size=$%02Xx%02X expected=$%02Xx%02X\n",
            name, (unsigned)result.flow, result.pc, cpu.stack,
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_X),
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y),
            Read(bus, WRAM_FIELD_OBJECT_WIDTH),
            Read(bus, WRAM_FIELD_OBJECT_HEIGHT), expected_width, expected_height);
    return ok;
}

int main(void) {
    Bus bus = {(uint8_t *)calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    int passed =
        RunCase(&bus, &memory, 0xe0u, 4u, 10u, 9u, 13u, 5u, 3u,
            "ordinary endpoints") &&
        RunCase(&bus, &memory, 0xe0u, 0xfau, 0x10u, 5u, 0x12u, 0x0bu, 2u,
            "8-bit X wrap") &&
        RunCase(&bus, &memory, 0xe0u, 0x77u, 0x88u, 0x77u, 0x88u, 0u, 0u,
            "equal endpoints");
    for (unsigned index = 0u; index < 32u && passed; ++index) {
        const uint8_t selector = (uint8_t)(0xe0u + index);
        if (selector == 0xfbu) continue; /* $FB is the event-slot special case. */
        const uint8_t source_x = (uint8_t)(index * 7u + 3u);
        const uint8_t source_y = (uint8_t)(index * 5u + 1u);
        const uint8_t width = (uint8_t)(index % 9u);
        const uint8_t height = (uint8_t)(index % 7u);
        passed = RunCase(&bus, &memory, selector, source_x, source_y,
            (uint8_t)(source_x + width), (uint8_t)(source_y + height),
            width, height, "event-point selector");
    }
    if (passed)
        passed = RunCase(&bus, &memory, 0xfbu, 0xffu, 0xfeu, 0u, 0u, 1u, 1u,
            "current event-slot selector");
    free(bus.bytes);
    if (!passed) return 1;
    puts("event area: 31 event-point selectors, event-slot +1 wrap, 8-bit extents, and field preservation passed");
    return 0;
}
