#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t active, uint8_t kind, uint8_t tile_class,
                   uint8_t special, uint8_t button_high) {
    bus->bytes[VEHICLE_ACTIVE] = active;
    bus->bytes[VEHICLE_KIND] = kind;
    bus->bytes[SPECIAL_STATE] = special;
    bus->bytes[TILE_CLASS_DP] = tile_class;
    bus->bytes[BUTTON_HIGH_DP] = button_high;
    bus->bytes[PLAYER_MOVING] = 0u;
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
    const uint8_t gated = active ? tile_class == 0x40u : tile_class >= 0x30u;
    const uint8_t accepted = !gated || (special && (button_high & 0x80u));
    const unsigned expected_calls = 2u +
        (unsigned)(active && !kind && tile_class != 0x30u && tile_class != 0x40u) * 2u;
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
        fprintf(stderr, "active=%u kind=$%02X class=$%02X special=$%02X button=$%02X: flow=%u pc=$%06X carry=%u moving=%u calls=%u expected=%u bad=%u\n",
                active, kind, tile_class, special, button_high,
                (unsigned)result.flow, (unsigned)result.pc, cpu.carry,
                moving, child.calls, expected_calls, child.bad_call);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned active = 0u; active < 2u; ++active) {
        for (unsigned kind_nonzero = 0u; kind_nonzero < 2u; ++kind_nonzero) {
            for (unsigned tile_class = 0u; tile_class < 256u; ++tile_class) {
                for (unsigned special = 0u; special < 2u; ++special) {
                    for (unsigned button_high = 0u; button_high < 2u; ++button_high) {
                        if (!RunCase(&bus, &memory, (uint8_t)active,
                                     (uint8_t)kind_nonzero, (uint8_t)tile_class,
                                     (uint8_t)special,
                                     (uint8_t)(button_high ? 0x80u : 0u))) {
                            free(bus.bytes);
                            return 1;
                        }
                        ++checks;
                    }
                }
            }
        }
    }
    for (unsigned kind = 0u; kind < 256u; ++kind) {
        if (!RunCase(&bus, &memory, 1u, (uint8_t)kind, 0x31u, 0u, 0u)) {
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    for (unsigned special = 0u; special < 256u; ++special) {
        if (!RunCase(&bus, &memory, 0u, 0u, 0x30u, (uint8_t)special, 0x80u) ||
            !RunCase(&bus, &memory, 1u, 0u, 0x40u, (uint8_t)special, 0x80u)) {
            free(bus.bytes);
            return 1;
        }
        checks += 2u;
    }
    for (unsigned button_high = 0u; button_high < 256u; ++button_high) {
        if (!RunCase(&bus, &memory, 0u, 0u, 0x30u, 1u,
                     (uint8_t)button_high) ||
            !RunCase(&bus, &memory, 1u, 0u, 0x40u, 1u,
                     (uint8_t)button_high)) {
            free(bus.bytes);
            return 1;
        }
        checks += 2u;
    }
    if (checks != 5376u) {
        fprintf(stderr, "world-map move gate checks: %u/5376 passed\n", checks);
        free(bus.bytes);
        return 1;
    }
    printf("world-map move gate checks: %u passed (full class domain, active/kind gates, special-state bytes, and button bytes)\n",
           checks);
    free(bus.bytes);
    return 0;
}
