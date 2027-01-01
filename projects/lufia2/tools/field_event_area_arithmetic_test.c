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

static void SeedArea(Bus *bus, uint8_t source_x, uint8_t source_y,
                     uint8_t end_x, uint8_t end_y) {
    Write(bus, WRAM_FIELD_EVENT_POINT_X, source_x);
    Write(bus, WRAM_FIELD_EVENT_POINT_Y, source_y);
    Write(bus, WRAM_FIELD_EVENT_POINT_COPY_X, end_x);
    Write(bus, WRAM_FIELD_EVENT_POINT_COPY_Y, end_y);
    Write(bus, WRAM_FIELD_OBJECT_WIDTH, 0x5au);
    Write(bus, WRAM_FIELD_OBJECT_HEIGHT, 0x6bu);
    Write(bus, WRAM_FIELD_SELECTED_OBJECT_RECORD_ID, 0xb6u);
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t source_x, uint8_t source_y,
                   uint8_t end_x, uint8_t end_y,
                   uint8_t expected_width, uint8_t expected_height,
                   const char *name) {
    memset(bus->bytes, 0, BUS_SIZE);
    SeedArea(bus, source_x, source_y, end_x, end_y);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7fu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0x00e0u; /* Event area selector for event-point record zero. */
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
    const int passed =
        RunCase(&bus, &memory, 4u, 10u, 9u, 13u, 5u, 3u, "ordinary endpoints") &&
        RunCase(&bus, &memory, 0xfau, 0x10u, 5u, 0x12u, 0x0bu, 2u, "8-bit X wrap") &&
        RunCase(&bus, &memory, 0x77u, 0x88u, 0x77u, 0x88u, 0u, 0u, "equal endpoints");
    free(bus.bytes);
    if (!passed) return 1;
    puts("event area arithmetic: 8-bit end-minus-start, modulo wrap, and adjacent field preservation passed");
    return 0;
}
