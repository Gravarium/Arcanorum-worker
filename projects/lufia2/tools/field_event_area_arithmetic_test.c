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

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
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

static int RunActorAreaCase(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    /* Header-list pointer at $7E:F022 and 64 three-byte actor records. */
    Write16(bus, EVENT_LIST_RECORD + 0x22u, 0x0030u);
    for (unsigned index = 0u; index < 64u; ++index) {
        const uint32_t record = EVENT_LIST_RECORD + 0x30u + index * 3u;
        Write(bus, record, (uint8_t)index);
        Write(bus, record + 1u, (uint8_t)(index * 3u + 4u));
        Write(bus, record + 2u, (uint8_t)(index * 7u + 10u));
    }

    for (unsigned index = 0u; index < 64u; ++index) {
        const uint8_t source_x = (uint8_t)(index * 3u + 4u);
        const uint8_t source_y = (uint8_t)(index * 7u + 10u);
        const uint8_t width = (uint8_t)(index % 11u);
        const uint8_t height = (uint8_t)(index % 9u);
        const uint8_t end_x = (uint8_t)(source_x + width);
        const uint8_t end_y = (uint8_t)(source_y + height);
        Write(bus, 0x00a1u, end_x);
        Write(bus, 0x00a2u, end_y);
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x80u;
        cpu.data_bank = 0x7fu;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator = (uint16_t)(0x20u + index);
        const Lufia2ExecutionResult result = Lufia2FieldReadObjectRegionArea(memory, &cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80ce9fu ||
            cpu.data_bank != 0x7fu || cpu.stack != 0x1ff0u ||
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_X) != source_x ||
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y) != source_y ||
            Read(bus, WRAM_FIELD_OBJECT_WIDTH) != width ||
            Read(bus, WRAM_FIELD_OBJECT_HEIGHT) != height ||
            Read(bus, 0x00a1u) != end_x || Read(bus, 0x00a2u) != end_y) {
            fprintf(stderr,
                "actor area selector $%02X: flow=%u PC=$%06X DB=$%02X S=$%04X start=$%02X/$%02X size=$%02Xx%02X expected=$%02X/$%02X + %02Xx%02X\n",
                (unsigned)(0x20u + index), (unsigned)result.flow, result.pc,
                cpu.data_bank, cpu.stack,
                Read(bus, WRAM_FIELD_OBJECT_SOURCE_X),
                Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y),
                Read(bus, WRAM_FIELD_OBJECT_WIDTH),
                Read(bus, WRAM_FIELD_OBJECT_HEIGHT), source_x, source_y,
                width, height);
            return 0;
        }
    }
    return 1;
}

static int RunSentinelActorSelector(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    Write16(bus, EVENT_LIST_RECORD + 0x22u, 0x0030u);
    /* In this fixture the terminal $FF entry also matches the requested key. */
    Write(bus, EVENT_LIST_RECORD + 0x30u, 0xffu);
    Write(bus, EVENT_LIST_RECORD + 0x31u, 0x44u);
    Write(bus, EVENT_LIST_RECORD + 0x32u, 0x55u);
    Write(bus, 0x00a1u, 0x46u);
    Write(bus, 0x00a2u, 0x56u);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7fu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0x1fu;
    const Lufia2ExecutionResult result = Lufia2FieldReadObjectRegionArea(memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80ce9fu && cpu.data_bank == 0x7fu && cpu.stack == 0x1ff0u &&
        Read(bus, WRAM_FIELD_OBJECT_SOURCE_X) == 0x44u &&
        Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y) == 0x55u &&
        Read(bus, WRAM_FIELD_OBJECT_WIDTH) == 2u &&
        Read(bus, WRAM_FIELD_OBJECT_HEIGHT) == 1u;
    if (!ok)
        fprintf(stderr,
            "$1F sentinel-key selector: flow=%u PC=$%06X DB=$%02X S=$%04X start=$%02X/$%02X size=$%02Xx%02X\n",
            (unsigned)result.flow, result.pc, cpu.data_bank, cpu.stack,
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_X), Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y),
            Read(bus, WRAM_FIELD_OBJECT_WIDTH), Read(bus, WRAM_FIELD_OBJECT_HEIGHT));
    return ok;
}

static int RunWrappedActorAreaSelectors(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    const uint16_t records_offset = 0x0030u;
    Write16(bus, EVENT_LIST_RECORD + 0x22u, records_offset);
    for (unsigned index = 0u; index < 31u; ++index) {
        const uint32_t record = EVENT_LIST_RECORD + records_offset + (64u + index) * 3u;
        Write(bus, record, (uint8_t)(0xe0u + index));
        Write(bus, record + 1u, (uint8_t)(index * 9u + 7u));
        Write(bus, record + 2u, (uint8_t)(index * 5u + 3u));
    }

    for (unsigned index = 0u; index < 31u; ++index) {
        const uint8_t source_x = (uint8_t)(index * 9u + 7u);
        const uint8_t source_y = (uint8_t)(index * 5u + 3u);
        const uint8_t width = (uint8_t)(index % 13u);
        const uint8_t height = (uint8_t)(index % 10u);
        const uint8_t end_x = (uint8_t)(source_x + width);
        const uint8_t end_y = (uint8_t)(source_y + height);
        Write(bus, 0x00a1u, end_x);
        Write(bus, 0x00a2u, end_y);
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x80u;
        cpu.data_bank = 0x7fu;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator = (uint16_t)index; /* $00-$1E subtracts $20 to $E0-$FE. */
        const Lufia2ExecutionResult result = Lufia2FieldReadObjectRegionArea(memory, &cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80ce9fu ||
            cpu.data_bank != 0x7fu || cpu.stack != 0x1ff0u ||
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_X) != source_x ||
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y) != source_y ||
            Read(bus, WRAM_FIELD_OBJECT_WIDTH) != width ||
            Read(bus, WRAM_FIELD_OBJECT_HEIGHT) != height) {
            fprintf(stderr,
                "wrapped actor selector $%02X: flow=%u PC=$%06X DB=$%02X S=$%04X start=$%02X/$%02X size=$%02Xx%02X expected=$%02X/$%02X + %02Xx%02X\n",
                (unsigned)index, (unsigned)result.flow, result.pc,
                cpu.data_bank, cpu.stack,
                Read(bus, WRAM_FIELD_OBJECT_SOURCE_X),
                Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y),
                Read(bus, WRAM_FIELD_OBJECT_WIDTH),
                Read(bus, WRAM_FIELD_OBJECT_HEIGHT), source_x, source_y,
                width, height);
            return 0;
        }
    }
    return 1;
}

static int RunListAreaSelectors(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    const uint16_t records_offset = 0x0040u;
    Write16(bus, EVENT_LIST_RECORD + 0x24u, records_offset);
    for (unsigned index = 0u; index < 128u; ++index) {
        const uint8_t source_x = (uint8_t)(index * 3u + 9u);
        const uint8_t source_y = (uint8_t)(index * 7u + 2u);
        const uint8_t width = (uint8_t)(index % 11u);
        const uint8_t height = (uint8_t)(index % 9u);
        const uint8_t end_x = (uint8_t)(source_x + width);
        const uint8_t end_y = (uint8_t)(source_y + height);
        const uint32_t record = EVENT_LIST_RECORD + records_offset + index * 5u;
        Write(bus, record, (uint8_t)index);
        Write16(bus, record + 1u,
            (uint16_t)(source_x | ((uint16_t)source_y << 8u)));
        Write16(bus, record + 3u,
            (uint16_t)(end_x | ((uint16_t)end_y << 8u)));
    }

    for (unsigned index = 0u; index < 128u; ++index) {
        const uint8_t source_x = (uint8_t)(index * 3u + 9u);
        const uint8_t source_y = (uint8_t)(index * 7u + 2u);
        const uint8_t width = (uint8_t)(index % 11u);
        const uint8_t height = (uint8_t)(index % 9u);
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x80u;
        cpu.data_bank = 0x7fu;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator = (uint16_t)(0x60u + index);
        const Lufia2ExecutionResult result = Lufia2FieldReadObjectRegionArea(memory, &cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80ce9fu ||
            cpu.data_bank != 0x7fu || cpu.stack != 0x1ff0u ||
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_X) != source_x ||
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y) != source_y ||
            Read(bus, WRAM_FIELD_OBJECT_WIDTH) != width ||
            Read(bus, WRAM_FIELD_OBJECT_HEIGHT) != height) {
            fprintf(stderr,
                "event-list area selector $%02X: flow=%u PC=$%06X DB=$%02X S=$%04X start=$%02X/$%02X size=$%02Xx%02X expected=$%02X/$%02X + %02Xx%02X\n",
                (unsigned)(0x60u + index), (unsigned)result.flow, result.pc,
                cpu.data_bank, cpu.stack,
                Read(bus, WRAM_FIELD_OBJECT_SOURCE_X),
                Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y),
                Read(bus, WRAM_FIELD_OBJECT_WIDTH),
                Read(bus, WRAM_FIELD_OBJECT_HEIGHT), source_x, source_y,
                width, height);
            return 0;
        }
    }
    return 1;
}

static int RunListAreaMiss(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    const uint16_t records_offset = 0x0040u;
    Write16(bus, EVENT_LIST_RECORD + 0x24u, records_offset);
    for (unsigned index = 0u; index < 127u; ++index) {
        const uint32_t record = EVENT_LIST_RECORD + records_offset + index * 5u;
        Write(bus, record, (uint8_t)index);
    }
    Write(bus, EVENT_LIST_RECORD + records_offset + 127u * 5u, 0xffu);
    /* The list miss leaves this pre-existing box in DP $9F-$A2. */
    Write(bus, 0x009fu, 4u);
    Write(bus, 0x00a0u, 10u);
    Write(bus, 0x00a1u, 9u);
    Write(bus, 0x00a2u, 13u);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7fu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0xdfu; /* Lookup key $7F, absent before sentinel. */
    const Lufia2ExecutionResult result = Lufia2FieldReadObjectRegionArea(memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80ce9fu && cpu.data_bank == 0x7fu && cpu.stack == 0x1ff0u &&
        Read(bus, WRAM_FIELD_OBJECT_SOURCE_X) == 4u &&
        Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y) == 10u &&
        Read(bus, WRAM_FIELD_OBJECT_WIDTH) == 5u &&
        Read(bus, WRAM_FIELD_OBJECT_HEIGHT) == 3u &&
        Read(bus, 0x009fu) == 4u && Read(bus, 0x00a0u) == 10u &&
        Read(bus, 0x00a1u) == 9u && Read(bus, 0x00a2u) == 13u;
    if (!ok)
        fprintf(stderr,
            "event-list miss: flow=%u PC=$%06X DB=$%02X S=$%04X start=$%02X/$%02X size=$%02Xx%02X\n",
            (unsigned)result.flow, result.pc, cpu.data_bank, cpu.stack,
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_X), Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y),
            Read(bus, WRAM_FIELD_OBJECT_WIDTH), Read(bus, WRAM_FIELD_OBJECT_HEIGHT));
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
    if (passed) passed = RunActorAreaCase(&bus, &memory);
    if (passed) passed = RunSentinelActorSelector(&bus, &memory);
    if (passed) passed = RunWrappedActorAreaSelectors(&bus, &memory);
    if (passed) passed = RunListAreaSelectors(&bus, &memory);
    if (passed) passed = RunListAreaMiss(&bus, &memory);
    free(bus.bytes);
    if (!passed) return 1;
    puts("event area: point, slot, actor, wrapped actor, sentinel-key, and list paths passed");
    return 0;
}
