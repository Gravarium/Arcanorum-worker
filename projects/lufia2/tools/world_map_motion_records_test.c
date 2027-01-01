#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    TABLE_BASE = 0x862000u,
    RECORD_BASE = 0x863000u,
    MOTION_POINTERS = 0x861206u,
    MOTION_VALUES = 0x86121au,
    DP_RECORD_OFFSET = 0x02u,
    DP_RECORDS_LEFT = 0x04u
};

static const uint32_t destinations[7] = {
    0x8611e8u, 0x8611eau, 0x861210u, 0x861212u,
    0x861214u, 0x861216u, 0x861218u
};
static const uint32_t mirrors[7] = {
    0u, 0u, 0x861247u, 0x861249u, 0x8611fcu, 0x8611feu, 0x861200u
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Set16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static uint16_t Get16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] |
        (uint16_t)((uint16_t)bus->bytes[address + 1u] << 8));
}

static int RunCase(Bus *bus, const Lufia2Memory *memory, const char *name,
                   uint16_t initial_y) {
    memset(bus->bytes, 0, BUS_SIZE);
    for (unsigned record = 0u; record < 5u; ++record) {
        const uint16_t pointer = (uint16_t)(0x3000u + record * 2u);
        Set16(bus, TABLE_BASE + record * 2u, pointer);
        Set16(bus, 0x860000u + pointer, (uint16_t)(0x5100u + record * 0x101u));
        Set16(bus, MOTION_VALUES + record * 2u, 0xeeeeu);
        Set16(bus, MOTION_POINTERS + record * 2u, 0xddddu);
    }
    for (unsigned field = 0u; field < 7u; ++field) {
        if (initial_y)
            Set16(bus, 0x860000u + initial_y + field * 2u,
                  (uint16_t)(0x7100u + field * 0x101u));
        Set16(bus, destinations[field], 0xaaaau);
        if (mirrors[field]) Set16(bus, mirrors[field], 0xbbbbu);
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.x = 0x2000u;
    cpu.y = initial_y;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapLoadMotionRecords(
        memory, &cpu);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8694d3u &&
        cpu.x == initial_y && cpu.y == 0x3008u && cpu.stack == 0x1ff0u &&
        cpu.data_bank == 0x86u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && Get16(bus, DP_RECORD_OFFSET) == 10u &&
        Get16(bus, DP_RECORDS_LEFT) == 0u;
    for (unsigned record = 0u; record < 5u; ++record) {
        const uint16_t expected_pointer = (uint16_t)(0x3000u + record * 2u);
        const uint16_t expected_value = (uint16_t)(0x5100u + record * 0x101u);
        ok &= Get16(bus, MOTION_POINTERS + record * 2u) == expected_pointer;
        ok &= Get16(bus, MOTION_VALUES + record * 2u) == expected_value;
    }
    for (unsigned field = 0u; field < 7u; ++field) {
        const uint16_t expected = initial_y
            ? (uint16_t)(0x7100u + field * 0x101u) : 0xaaaau;
        ok &= Get16(bus, destinations[field]) == expected;
        if (mirrors[field])
            ok &= Get16(bus, mirrors[field]) ==
                (initial_y ? expected : 0xbbbbu);
    }
    if (!ok) {
        fprintf(stderr, "%s: flow=%u pc=$%06X X=$%04X Y=$%04X offset=%u left=%u\n",
                name, (unsigned)result.flow, (unsigned)result.pc, cpu.x, cpu.y,
                Get16(bus, DP_RECORD_OFFSET), Get16(bus, DP_RECORDS_LEFT));
    }
    return ok;
}

static int RunWidthReject(Bus *bus, const Lufia2Memory *memory,
                          uint8_t accumulator_is_8_bit,
                          uint8_t index_is_8_bit) {
    memset(bus->bytes, 0, BUS_SIZE);
    Set16(bus, TABLE_BASE, 0x1234u);
    Set16(bus, MOTION_VALUES, 0x5678u);
    Set16(bus, DP_RECORD_OFFSET, 0x9abcu);
    Set16(bus, DP_RECORDS_LEFT, 0xdef0u);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.x = 0x2000u;
    cpu.y = 0x4000u;
    cpu.accumulator_is_8_bit = accumulator_is_8_bit;
    cpu.index_is_8_bit = index_is_8_bit;
    const Lufia2ExecutionResult result = Lufia2WorldMapLoadMotionRecords(
        memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x869470u && cpu.x == 0x2000u && cpu.y == 0x4000u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x86u &&
        cpu.accumulator_is_8_bit == accumulator_is_8_bit &&
        cpu.index_is_8_bit == index_is_8_bit &&
        Get16(bus, TABLE_BASE) == 0x1234u &&
        Get16(bus, MOTION_VALUES) == 0x5678u &&
        Get16(bus, DP_RECORD_OFFSET) == 0x9abcu &&
        Get16(bus, DP_RECORDS_LEFT) == 0xdef0u;
    if (!ok)
        fprintf(stderr, "width reject M8=%u X8=%u: flow=%u pc=$%06X\n",
                accumulator_is_8_bit, index_is_8_bit,
                (unsigned)result.flow, (unsigned)result.pc);
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    checks += (unsigned)RunCase(&bus, &memory, "five motion refs only", 0u);
    checks += (unsigned)RunCase(&bus, &memory,
        "five refs plus optional value copy", 0x4000u);
    checks += (unsigned)RunWidthReject(&bus, &memory, 0u, 0u);
    checks += (unsigned)RunWidthReject(&bus, &memory, 1u, 1u);
    checks += (unsigned)RunWidthReject(&bus, &memory, 0u, 1u);
    if (checks != 5u) {
        fprintf(stderr, "world-map motion record checks: %u/5 passed\n", checks);
        free(bus.bytes);
        return 1;
    }
    printf("world-map motion record checks: %u passed (two active paths, three M/X-width handoffs)\n",
           checks);
    free(bus.bytes);
    return 0;
}
