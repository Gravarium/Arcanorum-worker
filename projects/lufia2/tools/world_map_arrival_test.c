#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    MOTION_MODE = 0x8609e0u,
    MOTION_STATE = 0x8609e1u,
    ARRIVAL_X = 0x8609e3u,
    ARRIVAL_Y = 0x8609e4u,
    ARRIVAL_FLAG = 0x86123fu,
    TARGET_X_DP = 0x58u,
    TARGET_Y_DP = 0x5au
};

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct BoundaryState {
    uint32_t stop_at;
    unsigned calls;
    uint32_t last_pc;
} BoundaryState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Boundary(void *context, Lufia2CpuState *cpu, uint32_t pc) {
    BoundaryState *state = context;
    (void)cpu;
    ++state->calls;
    state->last_pc = pc;
    return pc != state->stop_at;
}

static int RunCase(Bus *bus, const Lufia2Memory *memory, const char *name,
                   uint8_t mode, uint8_t motion_state, uint8_t target_x,
                   uint8_t target_y, uint8_t arrival_x, uint8_t arrival_y,
                   uint8_t initial_flag, uint32_t stop_at,
                   uint32_t expected_pc, uint8_t expected_carry,
                   uint8_t expected_flag, uint8_t expected_dp0,
                   uint32_t expected_last_boundary) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->bytes[MOTION_MODE] = mode;
    bus->bytes[MOTION_STATE] = motion_state;
    bus->bytes[ARRIVAL_X] = arrival_x;
    bus->bytes[ARRIVAL_Y] = arrival_y;
    bus->bytes[ARRIVAL_FLAG] = initial_flag;
    bus->bytes[TARGET_X_DP] = target_x;
    bus->bytes[TARGET_Y_DP] = target_y;
    bus->bytes[0u] = 0x7fu;
    BoundaryState boundary = {stop_at, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.carry = 1u;
    const Lufia2ExecutionResult result = Lufia2WorldMapCheckArrivalWithBoundaries(
        memory, &cpu, 0x869ab8u, Boundary, &boundary);
    const int ok = result.flow == (stop_at ? LUFIA2_EXECUTION_BOUNDARY
                                           : LUFIA2_EXECUTION_RETURNED) &&
        result.pc == expected_pc && cpu.carry == expected_carry &&
        bus->bytes[ARRIVAL_FLAG] == expected_flag && bus->bytes[0u] == expected_dp0 &&
        boundary.last_pc == expected_last_boundary;
    if (!ok) {
        fprintf(stderr, "%s: flow=%u pc=$%06X carry=%u flag=$%02X dp0=$%02X boundary=$%06X calls=%u\n",
                name, (unsigned)result.flow, (unsigned)result.pc, cpu.carry,
                bus->bytes[ARRIVAL_FLAG], bus->bytes[0u], boundary.last_pc,
                boundary.calls);
    }
    return ok;
}

static int RunMovingCase(Bus *bus, const Lufia2Memory *memory, const char *name,
                         uint8_t mode, uint8_t motion_state, uint8_t target_x,
                         uint8_t target_y, uint8_t arrival_x, uint8_t arrival_y,
                         uint8_t expected_arrival) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->bytes[MOTION_MODE] = mode;
    bus->bytes[MOTION_STATE] = motion_state;
    bus->bytes[ARRIVAL_X] = arrival_x;
    bus->bytes[ARRIVAL_Y] = arrival_y;
    bus->bytes[ARRIVAL_FLAG] = 0x55u;
    bus->bytes[TARGET_X_DP] = target_x;
    bus->bytes[TARGET_Y_DP] = target_y;
    bus->bytes[0u] = 0x7fu;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.carry = 1u;
    const Lufia2ExecutionResult result = Lufia2WorldMapCheckMovingArrival(
        memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == (expected_arrival ? 0x869ad8u : 0x869adau) &&
        cpu.carry == expected_arrival &&
        bus->bytes[ARRIVAL_FLAG] == (expected_arrival ? 0xffu : 0x55u) &&
        bus->bytes[0u] == (expected_arrival ? 0u : 0x7fu) &&
        cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr, "%s: flow=%u pc=$%06X carry=%u flag=$%02X dp0=$%02X\n",
                name, (unsigned)result.flow, (unsigned)result.pc, cpu.carry,
                bus->bytes[ARRIVAL_FLAG], bus->bytes[0u]);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    checks += (unsigned)RunCase(&bus, &memory, "matching stopped arrival",
        0u, 0u, 0x12u, 0x34u, 0x12u, 0x34u, 0x55u, 0u,
        0x869ad8u, 1u, 0xffu, 0u, 0x869ad0u);
    checks += (unsigned)RunCase(&bus, &memory, "nonzero motion mode",
        1u, 0u, 1u, 2u, 1u, 2u, 0x55u, 0u,
        0x869adau, 0u, 0x55u, 0x7fu, 0x869ad9u);
    checks += (unsigned)RunCase(&bus, &memory, "motion state active",
        0u, 1u, 1u, 2u, 1u, 2u, 0x55u, 0u,
        0x869adau, 0u, 0x55u, 0x7fu, 0x869ad9u);
    checks += (unsigned)RunCase(&bus, &memory, "X mismatch",
        0u, 0u, 2u, 2u, 1u, 2u, 0x55u, 0u,
        0x869adau, 0u, 0x55u, 0x7fu, 0x869ad9u);
    checks += (unsigned)RunCase(&bus, &memory, "Y mismatch",
        0u, 0u, 1u, 3u, 1u, 2u, 0x55u, 0u,
        0x869adau, 0u, 0x55u, 0x7fu, 0x869ad9u);
    checks += (unsigned)RunCase(&bus, &memory, "stop at entry boundary",
        0u, 0u, 1u, 2u, 1u, 2u, 0x55u, 0x869ab8u,
        0x869ab8u, 1u, 0x55u, 0x7fu, 0x869ab8u);
    checks += (unsigned)RunCase(&bus, &memory, "stop before state check",
        0u, 0u, 1u, 2u, 1u, 2u, 0x55u, 0x869ac2u,
        0x869ac2u, 1u, 0x55u, 0x7fu, 0x869ac2u);
    checks += (unsigned)RunMovingCase(&bus, &memory, "moving mode 2 matches",
        2u, 0u, 4u, 5u, 4u, 5u, 1u);
    checks += (unsigned)RunMovingCase(&bus, &memory, "moving mode 3 remains active",
        3u, 0u, 4u, 5u, 4u, 5u, 0u);
    checks += (unsigned)RunMovingCase(&bus, &memory, "moving mode 1 wraps nonzero",
        1u, 0u, 4u, 5u, 4u, 5u, 0u);
    checks += (unsigned)RunMovingCase(&bus, &memory, "moving mode 2 with state active",
        2u, 1u, 4u, 5u, 4u, 5u, 0u);
    for (unsigned mode = 0u; mode < 256u; ++mode) {
        checks += (unsigned)RunMovingCase(&bus, &memory,
            "exhaustive moving mode byte", (uint8_t)mode, 0u,
            4u, 5u, 4u, 5u, (uint8_t)(mode == 2u));
    }
    if (checks != 267u) {
        fprintf(stderr, "world-map arrival checks: %u/267 passed\n", checks);
        free(bus.bytes);
        return 1;
    }
    printf("world-map arrival checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
