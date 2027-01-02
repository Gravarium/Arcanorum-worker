#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ENCOUNTER_DISABLED = 0x8609eau,
    WORLD_MAP_MODE = 0x8611deu,
    ENCOUNTER_LOCK = 0x86123fu,
    SPECIAL_ENCOUNTERS = 0x8609e1u,
    STEP_COUNT = 0x8611e3u,
    PREVIOUS_STEP_COUNT = 0x8611e4u
};
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint8_t expected_bound;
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
    if (child->calls != 0u || target != 0x808299u || site != 0x869c97u ||
        frame_size != 3u || !cpu->accumulator_is_8_bit ||
        (uint8_t)cpu->accumulator != child->expected_bound)
        child->bad = 1u;
    ++child->calls;
    cpu->accumulator = 0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->decimal = 0u;
    SimulateRtlFrame(child->memory, cpu);
    return child->bad ? 0u : 1u;
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t step, uint8_t previous) {
    bus->bytes[ENCOUNTER_DISABLED] = 0u;
    bus->bytes[WORLD_MAP_MODE] = 0u;
    bus->bytes[ENCOUNTER_LOCK] = 0u;
    bus->bytes[SPECIAL_ENCOUNTERS] = 0u;
    bus->bytes[STEP_COUNT] = step;
    bus->bytes[PREVIOUS_STEP_COUNT] = previous;
    const uint8_t expects_random = step >= 6u && previous != step;
    const unsigned sum = (unsigned)step + 0xd6u;
    const uint8_t bound = sum > 0xffu ? 0xffu : (uint8_t)sum;
    ChildState child = {memory, bound, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.direct_page = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapCheckEncounter(
        memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869ca5u && child.calls == (expects_random ? 1u : 0u) &&
        !child.bad && bus->bytes[PREVIOUS_STEP_COUNT] == step &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x86u &&
        cpu.direct_page == 0u && cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr,
            "step=$%02X previous=$%02X: flow=%u pc=$%06X rng=%u expected=%u bound=$%02X\n",
            step, previous, (unsigned)result.flow, (unsigned)result.pc,
            child.calls, expects_random, child.expected_bound);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (unsigned step = 0u; step <= 0xffu; ++step) {
        for (unsigned previous = 0u; previous < 0xffu; ++previous) {
            if (!RunCase(&bus, &memory, (uint8_t)step, (uint8_t)previous)) {
                free(bus.bytes);
                fprintf(stderr, "world-map encounter chance checks: %u/65280 passed\n",
                        passed);
                return 1;
            }
            ++passed;
        }
    }
    free(bus.bytes);
    printf("world-map encounter chance checks: %u passed (step/previous domain, RNG=0)\n",
           passed);
    return 0;
}
