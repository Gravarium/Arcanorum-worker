#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/dp_scratch.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, PROBE_X = 0x8fu, PROBE_Y = 0x91u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void PutActor(Bus *bus, unsigned slot, uint8_t state,
                     uint8_t x, uint8_t y) {
    const uint32_t base = 0x7e0000u;
    bus->bytes[base + WRAM_ACTOR_STATE + slot] = state;
    bus->bytes[base + WRAM_ACTOR_TILE_X + slot] = x;
    bus->bytes[base + WRAM_ACTOR_TILE_Y + slot] = y;
}

static int RunCase(Bus *bus, const char *name, uint8_t span,
                   int candidate_slot, uint8_t candidate_state,
                   uint8_t actor_x, uint8_t actor_y,
                   uint8_t probe_x, uint8_t probe_y) {
    memset(bus->bytes, 0, BUS_SIZE);
    Lufia2Memory memory = {Read, Write, bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus->bytes[PROBE_X] = probe_x;
    bus->bytes[PROBE_Y] = probe_y;
    for (unsigned slot = 0u; slot < WRAM_ACTOR_STATE_COUNT; ++slot)
        bus->bytes[WRAM_UNK_7FE216 + slot] = span;
    if (candidate_slot > 8)
        PutActor(bus, 8u, 0x04u, probe_x, probe_y);
    if (candidate_slot >= 0)
        PutActor(bus, (unsigned)candidate_slot, candidate_state,
                 actor_x, actor_y);

    const Lufia2ExecutionResult result =
        Lufia2FieldFindActorAtProbe(&memory, &cpu);
    const int found = candidate_slot >= 0 && !(candidate_state & 0x04u) &&
        actor_y == probe_y &&
        (actor_x == probe_x || (span >= 2u && (uint8_t)(actor_x + 1u) == probe_x));
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x83bb07u && cpu.carry == (uint8_t)found &&
        (!found || (cpu.x == (uint16_t)candidate_slot &&
                    bus->bytes[DP_SCRATCH_C] == (uint8_t)candidate_slot)) &&
        cpu.program_bank == 0x83u && cpu.data_bank == 0x7eu &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.direct_page && !cpu.decimal;
    if (!ok)
        fprintf(stderr, "FAIL %s: flow=%u pc=$%06X carry=%u X=$%04X scratch=$%02X expected-found=%d\n",
                name, result.flow, result.pc, cpu.carry, cpu.x,
                bus->bytes[DP_SCRATCH_C], found);
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    unsigned passed = 0u;

    passed += (unsigned)RunCase(&bus, "exact slot-8 target", 1u,
        8, 0u, 5u, 6u, 5u, 6u);
    passed += (unsigned)RunCase(&bus, "skip busy slot then match slot 9", 1u,
        9, 0u, 5u, 6u, 5u, 6u);
    PutActor(&bus, 8u, 0x04u, 5u, 6u);
    passed += (unsigned)RunCase(&bus, "state-bit-04 target rejected", 1u,
        8, 0x04u, 5u, 6u, 5u, 6u);
    passed += (unsigned)RunCase(&bus, "wide actor right edge matches", 2u,
        8, 0u, 4u, 6u, 5u, 6u);
    passed += (unsigned)RunCase(&bus, "one-tile actor width rejects edge", 1u,
        8, 0u, 4u, 6u, 5u, 6u);
    passed += (unsigned)RunCase(&bus, "wrong row rejects candidate", 2u,
        8, 0u, 5u, 7u, 5u, 6u);
    passed += (unsigned)RunCase(&bus, "last actor slot 39 is scanned", 1u,
        39, 0u, 5u, 6u, 5u, 6u);
    passed += (unsigned)RunCase(&bus, "empty candidate scan", 1u,
        -1, 0u, 0u, 0u, 5u, 6u);

    free(bus.bytes);
    if (passed != 8u) {
        fprintf(stderr, "field actor-probe checks: %u/8 passed\n", passed);
        return 1;
    }
    puts("field actor-probe checks: 8 passed (slots 8-39, busy-state gate, width and row predicates)");
    return 0;
}
