#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/ancient_cave.h"
#include "lufia2/execution.h"

enum {
    BUS_SIZE = 0x1000000u,
    RESET_TABLE = 0x848b59u,
    CAVE_MODE = 0x7fe759u,
    DEFEAT_COUNT = 0x7e0b6cu,
    RESET_FLAGS = 0x7e05b5u,
    RELOAD_FLAGS = 0x7e05b3u,
    RESET_MARKER = 0x7e05c0u,
    TRANSITION_SOURCE = 0x7e05b4u,
};

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct ChildTrace { uint32_t targets[4]; unsigned count; } ChildTrace;

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = (TestBus *)context;
    return bus->bytes[address & 0xffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = (TestBus *)context;
    bus->bytes[address & 0xffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildTrace *trace = (ChildTrace *)context;
    (void)site;
    if ((target != 0x81ed35u && target != 0x82c2fdu) ||
        (frame_size != 2u && frame_size != 3u) || trace->count >= 4u)
        return 0u;
    trace->targets[trace->count++] = target;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return 1u;
}

static int RunBoundary(TestBus *bus, const Lufia2Memory *memory, uint16_t before) {
    Lufia2CpuState cpu;
    ChildTrace trace = {{0u}, 0u};
    memset(&cpu, 0, sizeof(cpu));
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    bus->bytes[RESET_TABLE] = 0xffu;
    bus->bytes[RESET_TABLE + 1u] = 0xffu;
    bus->bytes[CAVE_MODE] = 0x00u;
    bus->bytes[DEFEAT_COUNT] = (uint8_t)before;
    bus->bytes[DEFEAT_COUNT + 1u] = (uint8_t)(before >> 8);
    bus->bytes[RESET_FLAGS] = 0x05u;
    bus->bytes[RELOAD_FLAGS] = 0x02u;
    bus->bytes[RESET_MARKER] = 0x00u;
    bus->bytes[TRANSITION_SOURCE] = 0xffu;

    const Lufia2ExecutionResult result =
        Lufia2AncientCaveDefeat(memory, &cpu, Child, &trace);
    const uint16_t expected_count = before == 0xffffu ? 0xffffu : (uint16_t)(before + 1u);
    const uint16_t actual_count = (uint16_t)(bus->bytes[DEFEAT_COUNT] |
        ((uint16_t)bus->bytes[DEFEAT_COUNT + 1u] << 8));
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x848bc6u &&
        actual_count == expected_count && bus->bytes[CAVE_MODE] == 0xffu &&
        bus->bytes[RESET_FLAGS] == 0x8du && bus->bytes[RELOAD_FLAGS] == 0x42u &&
        bus->bytes[RESET_MARKER] == 0xf0u && bus->bytes[TRANSITION_SOURCE] == 0x00u &&
        trace.count == 2u && trace.targets[0] == 0x81ed35u && trace.targets[1] == 0x82c2fdu &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    if (!ok)
        fprintf(stderr, "detail: flow=%u pc=$%06x count=$%04x/%04x mode=$%02x flags=$%02x reload=$%02x marker=$%02x source=$%02x children=%u DBR=$%02x S=$%04x\n",
                (unsigned)result.flow, result.pc, actual_count, expected_count,
                bus->bytes[CAVE_MODE], bus->bytes[RESET_FLAGS], bus->bytes[RELOAD_FLAGS],
                bus->bytes[RESET_MARKER], bus->bytes[TRANSITION_SOURCE], trace.count,
                cpu.data_bank, cpu.stack);
    return ok;
}

int main(void) {
    TestBus bus = {0};
    Lufia2Memory memory;
    bus.bytes = (uint8_t *)calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};
    const uint16_t boundaries[] = {0u, 1u, 0xfffeu, 0xffffu};
    for (unsigned i = 0u; i < sizeof(boundaries) / sizeof(boundaries[0]); ++i) {
        if (!RunBoundary(&bus, &memory, boundaries[i])) {
            fprintf(stderr, "Ancient Cave defeat boundary failed for count $%04x\n", boundaries[i]);
            free(bus.bytes);
            return 1;
        }
    }
    puts("ancient cave defeat checks: 4 passed (counter saturation, mode, flags, child order)");
    free(bus.bytes);
    return 0;
}
