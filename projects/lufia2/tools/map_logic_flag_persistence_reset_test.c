#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    FLAGS_BASE = 0x7fd100u,
    FIRST_MAP_LOCAL_FLAG = 0x7fd104u,
    VARIABLES_END = 0x7fd134u,
    POINT_X = 0x7fd1a3u,
    POINT_Y = 0x7fd1e3u,
    POINT_COPY_X = 0x7fd223u,
    POINT_COPY_Y = 0x7fd263u,
    POINT_COUNT = 64u,
    POINT_END = 0x7fd2a3u,
    SLOT_STATE_BASE = 0x7fd134u,
    SLOT_STATE_END = 0x7fd19au,
};

typedef struct TestBus {
    uint8_t *bytes;
} TestBus;

static uint8_t read_byte(void *context, uint32_t address) {
    return ((TestBus *)context)->bytes[address & 0x00ffffffu];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    ((TestBus *)context)->bytes[address & 0x00ffffffu] = value;
}

static int check(const char *label, int condition) {
    if (!condition) {
        fprintf(stderr, "FAIL %s\n", label);
        return 0;
    }
    return 1;
}

static int all_value(const TestBus *bus, uint32_t start, size_t count,
                     uint8_t value) {
    for (size_t i = 0; i < count; ++i)
        if (bus->bytes[(start + (uint32_t)i) & 0x00ffffffu] != value)
            return 0;
    return 1;
}

int main(void) {
    TestBus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 2;
    memset(bus.bytes + FLAGS_BASE, 0xa5, POINT_END - FLAGS_BASE + 1u);

    Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result =
        Lufia2FieldResetMapEventState(&memory, &cpu);
    unsigned checks = 0u;
    checks += (unsigned)check("returns at map-event reset boundary",
        result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x83b5acu);
    checks += (unsigned)check("persistent first 32 flags stay intact",
        all_value(&bus, FLAGS_BASE, FIRST_MAP_LOCAL_FLAG - FLAGS_BASE, 0xa5u));
    checks += (unsigned)check("other 128 flags and 32 variables clear",
        all_value(&bus, FIRST_MAP_LOCAL_FLAG, VARIABLES_END - FIRST_MAP_LOCAL_FLAG, 0u));
    checks += (unsigned)check("thread pointers and state remain intact",
        all_value(&bus, SLOT_STATE_BASE, SLOT_STATE_END - SLOT_STATE_BASE, 0xa5u));
    checks += (unsigned)check("all four 64-byte point/area arrays clear",
        all_value(&bus, POINT_X, POINT_COUNT, 0u) &&
        all_value(&bus, POINT_Y, POINT_COUNT, 0u) &&
        all_value(&bus, POINT_COPY_X, POINT_COUNT, 0u) &&
        all_value(&bus, POINT_COPY_Y, POINT_COUNT, 0u));
    checks += (unsigned)check("neighbor after point arrays stays intact",
        bus.bytes[POINT_END] == 0xa5u);

    free(bus.bytes);
    printf("map logic flag persistence reset checks: %u passed\n", checks);
    return checks == 6u ? 0 : 1;
}
