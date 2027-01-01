#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    SPECIAL_LOCK = 0x8609e0u,
    SPECIAL_ENCOUNTERS = 0x8609e1u,
    PREVIOUS_STEP_COUNT = 0x8611e4u,
    CURRENT_STEP_COUNT = 0x8611e3u,
    PARTY_LEVEL = 0x860bbbu,
    SPECIAL_GROUPS = 0x869dc7u,
    ENCOUNTER_KIND = 0x7ff8a0u,
    ENCOUNTER_ENABLED = 0x7ff8a3u,
    ENCOUNTER_GROUP = 0x7ff8a4u
};
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint8_t random;
    unsigned calls;
    uint8_t bad;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    if (child->calls == 0u) {
        if (target != 0x808299u || site != 0x869cc5u || frame_size != 3u ||
            !cpu->accumulator_is_8_bit || (uint8_t)cpu->accumulator != 6u)
            child->bad = 1u;
        cpu->accumulator = child->random;
        cpu->accumulator_is_8_bit = 1u;
        cpu->index_is_8_bit = 0u;
        cpu->decimal = 0u;
        SimulateRtlFrame(child->memory, cpu);
        ++child->calls;
        return child->bad ? 0u : 1u;
    }
    if (child->calls == 1u && target == 0x869dd6u && site == 0x869d88u &&
        frame_size == 2u) {
        ++child->calls;
        return 0u;
    }
    child->bad = 1u;
    return 0u;
}

static uint8_t ExpectedIndex(uint8_t level, uint8_t random) {
    unsigned growth = level > 30u ? (unsigned)level - 30u : 0u;
    if (growth > 18u) growth = 18u;
    return (uint8_t)(random + growth / 2u);
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t level, uint8_t random) {
    const uint8_t step = (uint8_t)(level ^ random ^ 0x5au);
    bus->bytes[SPECIAL_LOCK] = 0u;
    bus->bytes[SPECIAL_ENCOUNTERS] = 1u;
    bus->bytes[0x8609eau] = 0u;
    bus->bytes[0x8611deu] = 0u;
    bus->bytes[0x86123fu] = 0u;
    bus->bytes[PREVIOUS_STEP_COUNT] = 0xffu;
    bus->bytes[CURRENT_STEP_COUNT] = step;
    bus->bytes[PARTY_LEVEL] = level;
    for (unsigned index = 0u; index < 15u; ++index)
        bus->bytes[SPECIAL_GROUPS + index] = (uint8_t)(0x40u + index);
    ChildState child = {memory, random, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.direct_page = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapCheckEncounter(
        memory, &cpu, Child, &child);
    const uint8_t index = ExpectedIndex(level, random);
    const int ok = result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
        result.pc == 0x869d88u && child.calls == 2u && !child.bad &&
        bus->bytes[ENCOUNTER_GROUP] == (uint8_t)(0x40u + index) &&
        bus->bytes[ENCOUNTER_KIND] == 3u &&
        bus->bytes[ENCOUNTER_ENABLED] == 1u &&
        bus->bytes[0x86f8a1u] == 0xffu &&
        bus->bytes[CURRENT_STEP_COUNT] == step;
    if (!ok) {
        fprintf(stderr,
            "level=$%02X rng=%u: flow=%u pc=$%06X calls=%u index=%u group=$%02X expected=$%02X bad=%u\n",
            level, random, (unsigned)result.flow, (unsigned)result.pc,
            child.calls, index, bus->bytes[ENCOUNTER_GROUP],
            (uint8_t)(0x40u + index), child.bad);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (unsigned level = 0u; level <= 0xffu; ++level) {
        for (unsigned random = 0u; random < 6u; ++random) {
            if (!RunCase(&bus, &memory, (uint8_t)level, (uint8_t)random)) {
                free(bus.bytes);
                fprintf(stderr, "world-map special encounter index: %u/1536 passed\n",
                        passed);
                return 1;
            }
            ++passed;
        }
    }
    free(bus.bytes);
    printf("world-map special encounter index checks: %u passed (all levels, scaled RNG 0..5)\n",
           passed);
    return 0;
}
