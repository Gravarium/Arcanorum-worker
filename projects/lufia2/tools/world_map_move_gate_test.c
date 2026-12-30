#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    VEHICLE_KIND = 0x8609e0u,
    VEHICLE_ACTIVE = 0x8609e1u,
    SPECIAL_STATE = 0x86057cu,
    TILE_CLASS_DP = 0x54u,
    BUTTON_HIGH_DP = 0x47u,
    TARGET_X_DP = 0x58u,
    PLAYER_MOVING = 0x0135u
};

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t bad_call;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    if (frame_size != 2u || (target != 0x869ab8u && target != 0x86992bu &&
                            target != 0x86a1ecu)) {
        state->bad_call = 1u;
        return 0u;
    }
    if (target == 0x869ab8u) {
        if (site != 0x8698e0u) state->bad_call = 1u;
        cpu->carry = 1u; /* the source then skips the tile-class reader */
    } else if (target == 0x86992bu) {
        if (site != 0x8698f7u && site != 0x869912u && site != 0x869926u)
            state->bad_call = 1u;
        cpu->carry = 0u;
    } else if (site != 0x869915u) {
        state->bad_call = 1u;
    }
    ++state->calls;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->decimal = 0u;
    SimulateRtsFrame(state->memory, cpu);
    return 1u;
}

static int RunCase(Bus *bus, const Lufia2Memory *memory, const char *name,
                   uint8_t active, uint8_t kind, uint8_t tile_class,
                   uint8_t special, uint8_t button_high, uint8_t accepted,
                   unsigned expected_calls) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->bytes[VEHICLE_ACTIVE] = active;
    bus->bytes[VEHICLE_KIND] = kind;
    bus->bytes[SPECIAL_STATE] = special;
    bus->bytes[TILE_CLASS_DP] = tile_class;
    bus->bytes[BUTTON_HIGH_DP] = button_high;
    ChildState child = {memory, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.x = 0x0120u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus->bytes[TARGET_X_DP] = 0x00u;
    bus->bytes[TARGET_X_DP + 1u] = 0x01u;
    const Lufia2ExecutionResult result = Lufia2WorldMapMovePlayerEast(
        memory, &cpu, Child, &child);
    const uint8_t moving = bus->bytes[PLAYER_MOVING];
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == (accepted ? 0x8698ffu : 0x86992au) &&
        cpu.carry == (accepted ? 0u : 1u) && moving == accepted &&
        bus->bytes[TARGET_X_DP] == 0x01u &&
        bus->bytes[TARGET_X_DP + 1u] == 0x01u &&
        child.calls == expected_calls && !child.bad_call && cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr, "%s: flow=%u pc=$%06X carry=%u moving=%u calls=%u bad=%u\n",
                name, (unsigned)result.flow, (unsigned)result.pc, cpu.carry,
                moving, child.calls, child.bad_call);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    checks += (unsigned)RunCase(&bus, &memory, "inactive class below $30",
        0u, 0u, 0x20u, 0u, 0u, 1u, 2u);
    checks += (unsigned)RunCase(&bus, &memory, "inactive class $30 gate closed",
        0u, 0u, 0x30u, 0u, 0x80u, 0u, 2u);
    checks += (unsigned)RunCase(&bus, &memory, "inactive class $30 gate open",
        0u, 0u, 0x30u, 1u, 0x80u, 1u, 2u);
    checks += (unsigned)RunCase(&bus, &memory, "active nonzero kind class $3F",
        1u, 1u, 0x3fu, 0u, 0u, 1u, 2u);
    checks += (unsigned)RunCase(&bus, &memory, "active zero kind class $30",
        1u, 0u, 0x30u, 0u, 0u, 1u, 2u);
    checks += (unsigned)RunCase(&bus, &memory, "active zero kind class $40 gate closed",
        1u, 0u, 0x40u, 0u, 0x80u, 0u, 2u);
    checks += (unsigned)RunCase(&bus, &memory, "active zero kind class $40 gate open",
        1u, 0u, 0x40u, 1u, 0x80u, 1u, 2u);
    checks += (unsigned)RunCase(&bus, &memory, "active zero kind class $31 restore call path",
        1u, 0u, 0x31u, 0u, 0u, 1u, 4u);
    if (checks != 8u) {
        fprintf(stderr, "world-map move gate checks: %u/8 passed\n", checks);
        free(bus.bytes);
        return 1;
    }
    printf("world-map move gate checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
