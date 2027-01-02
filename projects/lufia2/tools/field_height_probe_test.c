#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/dp_scratch.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24 };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint32_t targets[2];
    uint8_t values[2];
    uint8_t count;
    uint8_t calls;
    uint8_t bad_call;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    (void)site;
    if (child->calls >= child->count || target != child->targets[child->calls] ||
        (frame_size != 2u && frame_size != 3u)) {
        child->bad_call = 1u;
        return 0u;
    }
    LoadA8(cpu, child->values[child->calls++]);
    if (frame_size == 2u) SimulateRtsFrame(child->memory, cpu);
    else SimulateRtlFrame(child->memory, cpu);
    return 1u;
}

static int Run(uint8_t path, uint8_t initial_x, uint8_t initial_y,
               uint8_t first_height, uint8_t comparison_height,
               uint8_t tile_height, uint8_t expected_calls,
               uint8_t expected_x, uint8_t expected_y,
               uint8_t expected_carry, uint8_t bad_context) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    if (bad_context) cpu.decimal = 1u;
    Write(&bus, DP_PROBE_X, initial_x);
    Write(&bus, DP_PROBE_Y, initial_y);
    Write(&bus, DP_SCRATCH_A, comparison_height);

    ChildState child = {.memory = &memory, .count = expected_calls};
    if (expected_calls > 0u) {
        child.targets[0] = 0x83f988u;
        child.values[0] = first_height;
    }
    if (expected_calls > 1u) {
        child.targets[1] = 0x83fb71u;
        child.values[1] = tile_height;
    }
    Lufia2ExecutionResult result;
    if (path == 0u)
        result = Lufia2FieldProbeDownRightHeight(&memory, &cpu, Child, &child);
    else if (path == 1u)
        result = Lufia2FieldProbeDownLeftHeight(&memory, &cpu, Child, &child);
    else
        result = Lufia2FieldProbeDownThreeHeight(&memory, &cpu, Child, &child);

    const Lufia2ExecutionFlow expected_flow = bad_context
        ? LUFIA2_EXECUTION_BOUNDARY : LUFIA2_EXECUTION_RETURNED;
    const int ok = result.flow == expected_flow &&
        child.calls == expected_calls && !child.bad_call &&
        Read(&bus, DP_PROBE_X) == expected_x &&
        Read(&bus, DP_PROBE_Y) == expected_y &&
        cpu.carry == expected_carry && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x83u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr,
            "field height path=%u flow=%u calls=%u xy=%u,%u carry=%u pc=$%06X\n",
            path, result.flow, child.calls, Read(&bus, DP_PROBE_X),
            Read(&bus, DP_PROBE_Y), cpu.carry, result.pc);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned passed = 0u;
    passed += (unsigned)Run(0u, 10u, 20u, 3u, 0u, 0u, 1u,
        11u, 22u, 0u, 0u);
    passed += (unsigned)Run(1u, 10u, 20u, 4u, 4u, 0u, 1u,
        9u, 22u, 0u, 0u);
    passed += (unsigned)Run(2u, 10u, 20u, 4u, 3u, 8u, 2u,
        10u, 23u, 0u, 0u);
    passed += (unsigned)Run(2u, 10u, 20u, 4u, 3u, 9u, 2u,
        10u, 23u, 0u, 0u);
    passed += (unsigned)Run(2u, 10u, 20u, 4u, 3u, 7u, 2u,
        10u, 23u, 1u, 0u);
    passed += (unsigned)Run(0u, 10u, 20u, 0u, 0u, 0u, 0u,
        10u, 20u, 0u, 1u);
    if (passed != 6u) {
        fprintf(stderr, "field height probe checks: %u/6 passed\n", passed);
        return 1;
    }
    printf("field height probe checks: 6 passed (diagonal offsets, heights 3/8/9, scratch equality, rejection, context gate)\n");
    return 0;
}
