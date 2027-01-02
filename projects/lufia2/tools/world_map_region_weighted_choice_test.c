#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    TILE_LIST = 0x7fe000u,
    GROUP_TABLE = 0x97c493u,
    WEIGHT_TABLE = 0x97c494u,
    PREVIOUS_STEP = 0x8611e4u,
    STEP_COUNT = 0x8611e3u,
    TILE_X = 0x8611f2u,
    TILE_Y = 0x8611f4u,
    SPECIAL_ENCOUNTERS = 0x8609e1u,
    ENCOUNTER_KIND = 0x7ff8a0u,
    ENCOUNTER_ENABLED = 0x7ff8a3u,
    ENCOUNTER_GROUP = 0x7ff8a4u
};
typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiplier_a;
    uint8_t multiplier_b;
    uint16_t product;
} Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint16_t raw_random;
    uint16_t total_weight;
    uint8_t tile_class;
    unsigned random_calls;
    unsigned multiply_calls;
    unsigned random_helper_calls;
    unsigned tile_calls;
    unsigned handoff_calls;
    uint8_t bad;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    switch (address & 0xffffu) {
    case SNES_RDMPYL: return (uint8_t)bus->product;
    case SNES_RDMPYL + 1u: return (uint8_t)(bus->product >> 8);
    default: return bus->bytes[address];
    }
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    switch (address & 0xffffu) {
    case SNES_WRMPYA: bus->multiplier_a = value; break;
    case SNES_WRMPYB:
        bus->multiplier_b = value;
        bus->product = (uint16_t)((uint16_t)bus->multiplier_a * value);
        break;
    default: bus->bytes[address] = value; break;
    }
}

static void SetWeights(Bus *bus, const uint8_t weights[5]) {
    bus->bytes[TILE_LIST] = 0u;
    for (unsigned i = 0u; i < 5u; ++i) {
        bus->bytes[GROUP_TABLE + 2u * i] = (uint8_t)(0x50u + i);
        bus->bytes[WEIGHT_TABLE + 2u * i] = weights[i];
    }
}

static uint8_t ExpectedGroup(const uint8_t weights[5], uint16_t choice) {
    uint16_t sum = 0u;
    for (unsigned i = 0u; i < 5u; ++i) {
        sum = (uint16_t)(sum + weights[i]);
        const uint16_t decremented = (uint16_t)(sum - 1u);
        if (decremented >= choice) return (uint8_t)(0x50u + i);
    }
    return 0xffu;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    if (target == 0x869e3bu && site == 0x869d37u) {
        if (frame_size != 3u || cpu->accumulator_is_8_bit ||
            cpu->accumulator != child->total_weight ||
            child->random_helper_calls != 0u)
            child->bad = 1u;
        ++child->random_helper_calls;
        const Lufia2ExecutionResult scaled = Lufia2WorldMapRandomScaledWord(
            child->memory, cpu, Child, child);
        if (scaled.flow != LUFIA2_EXECUTION_RETURNED) child->bad = 1u;
        SimulateRtlFrame(child->memory, cpu);
    } else if (target == 0x8082c7u && frame_size == 3u) {
        const uint32_t expected_site = child->random_calls == 0u ?
            0x869e3eu : 0x869e44u;
        if (site != expected_site || child->random_calls > 1u)
            child->bad = 1u;
        cpu->accumulator = child->random_calls == 0u ?
            (uint8_t)child->raw_random : (uint8_t)(child->raw_random >> 8);
        ++child->random_calls;
        cpu->accumulator_is_8_bit = 1u;
        cpu->index_is_8_bit = 0u;
        cpu->decimal = 0u;
        SimulateRtlFrame(child->memory, cpu);
    } else if (target == 0x86a52fu && site == 0x869e4au && frame_size == 2u) {
        const Lufia2ExecutionResult product = Lufia2WorldMapMultiply16(
            child->memory, cpu);
        if (product.flow != LUFIA2_EXECUTION_RETURNED) child->bad = 1u;
        ++child->multiply_calls;
        SimulateRtsFrame(child->memory, cpu);
    } else if (target == 0x869a71u && site == 0x869d6bu && frame_size == 2u) {
        if (child->tile_calls != 0u) child->bad = 1u;
        ++child->tile_calls;
        if (target != 0x869a71u || site != 0x869d6bu || frame_size != 2u)
            child->bad = 1u;
        cpu->accumulator = child->tile_class;
        cpu->accumulator_is_8_bit = 1u;
        cpu->index_is_8_bit = 0u;
        cpu->decimal = 0u;
        SimulateRtsFrame(child->memory, cpu);
    } else if (target == 0x869dd6u && site == 0x869d88u && frame_size == 2u) {
        ++child->handoff_calls;
        if (child->handoff_calls != 1u || child->tile_calls != 1u)
            child->bad = 1u;
        return 0u;
    } else {
        child->bad = 1u;
        return 0u;
    }
    return child->bad ? 0u : 1u;
}

static int RunRawCase(Bus *bus, const Lufia2Memory *memory,
                      const uint8_t weights[5], uint16_t raw,
                      uint8_t tile_class) {
    uint16_t total = 0u;
    for (unsigned i = 0u; i < 5u; ++i) total = (uint16_t)(total + weights[i]);
    if (total == 0u) return 0;
    const uint16_t choice = (uint16_t)(((uint32_t)raw * total) >> 16);
    SetWeights(bus, weights);
    bus->bytes[PREVIOUS_STEP] = 0xffu;
    bus->bytes[STEP_COUNT] = 0x32u;
    bus->bytes[TILE_X] = 0u;
    bus->bytes[TILE_X + 1u] = 0u;
    bus->bytes[TILE_Y] = 0u;
    bus->bytes[TILE_Y + 1u] = 0u;
    bus->bytes[SPECIAL_ENCOUNTERS] = 0u;
    ChildState child = {memory, raw, total, tile_class,
                        0u, 0u, 0u, 0u, 0u, 0u};
    bus->multiplier_a = 0u;
    bus->multiplier_b = 0u;
    bus->product = 0u;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.direct_page = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapCheckEncounter(
        memory, &cpu, Child, &child);
    const uint8_t expected_group = ExpectedGroup(weights, choice);
    const uint8_t expected_kind = tile_class == 0x10u ? 0u : 4u;
    const int ok = result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
        result.pc == 0x869d88u && child.random_helper_calls == 1u &&
        child.random_calls == 2u && child.multiply_calls == 1u &&
        child.tile_calls == 1u && child.handoff_calls == 1u && !child.bad &&
        bus->bytes[ENCOUNTER_GROUP] == expected_group &&
        bus->bytes[ENCOUNTER_KIND] == expected_kind &&
        bus->bytes[ENCOUNTER_ENABLED] == 1u &&
        cpu.program_bank == 0x86u && cpu.data_bank == 0x86u &&
        cpu.direct_page == 0u;
    if (!ok) {
        fprintf(stderr,
            "weight total=%u choice=%u class=$%02X: flow=%u pc=$%06X calls=%u group=$%02X expected=$%02X kind=%u/%u bad=%u\n",
            total, choice, tile_class, (unsigned)result.flow,
            (unsigned)result.pc, child.random_helper_calls + child.random_calls +
            child.multiply_calls + child.tile_calls + child.handoff_calls,
            bus->bytes[ENCOUNTER_GROUP],
            expected_group, bus->bytes[ENCOUNTER_KIND], expected_kind,
            child.bad);
    }
    return ok;
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   const uint8_t weights[5], uint16_t choice,
                   uint8_t tile_class) {
    uint16_t total = 0u;
    for (unsigned i = 0u; i < 5u; ++i) total = (uint16_t)(total + weights[i]);
    if (total == 0u || choice >= total) return 0;
    const uint16_t raw = choice == 0u ? 0u :
        (uint16_t)(((uint32_t)choice * 0x10000u + total - 1u) / total);
    return (uint16_t)(((uint32_t)raw * total) >> 16) == choice &&
        RunRawCase(bus, memory, weights, raw, tile_class);
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint8_t sparse[5] = {2u, 0u, 3u, 1u, 0u};
    const uint8_t tail_only[5] = {0u, 0u, 0u, 0u, 7u};
    const uint8_t max_weights[5] = {0xffu, 0xffu, 0xffu, 0xffu, 0xffu};
    unsigned passed = 0u;
    for (uint16_t choice = 0u; choice < 6u; ++choice) {
        passed += (unsigned)RunCase(&bus, &memory, sparse, choice,
                                    (choice & 1u) ? 0x11u : 0x10u);
    }
    passed += (unsigned)RunCase(&bus, &memory, tail_only, 0u, 0x10u);
    passed += (unsigned)RunCase(&bus, &memory, tail_only, 6u, 0x11u);
    static const uint16_t boundaries[] = {
        0u, 254u, 255u, 509u, 510u, 764u, 765u, 1019u, 1020u, 1274u
    };
    for (unsigned i = 0u; i < sizeof(boundaries) / sizeof(boundaries[0]); ++i)
        passed += (unsigned)RunCase(&bus, &memory, max_weights, boundaries[i],
                                    (i & 1u) ? 0x11u : 0x10u);
    const uint8_t one_weight[5] = {1u, 0u, 0u, 0u, 0u};
    const uint8_t quarter_weights[5] = {51u, 51u, 51u, 51u, 51u};
    const uint8_t half_weights[5] = {102u, 102u, 102u, 102u, 102u};
    const uint8_t three_quarter_weights[5] = {153u, 153u, 153u, 153u, 153u};
    const uint8_t four_quarter_weights[5] = {204u, 204u, 204u, 204u, 204u};
    const uint8_t *exhaustive_weights[] = {
        one_weight, quarter_weights, half_weights, three_quarter_weights,
        four_quarter_weights, max_weights
    };
    unsigned exhaustive = 0u;
    for (unsigned row = 0u;
         row < sizeof(exhaustive_weights) / sizeof(exhaustive_weights[0]);
         ++row) {
        for (uint32_t raw = 0u; raw <= 0xffffu; ++raw)
            exhaustive += (unsigned)RunRawCase(
                &bus, &memory, exhaustive_weights[row], (uint16_t)raw,
                (raw & 1u) ? 0x11u : 0x10u);
    }
    if (passed != 18u || exhaustive != 6u * 65536u) {
        free(bus.bytes);
        fprintf(stderr,
            "world-map weighted choice checks: %u/18 selected, %u/%u raw\n",
            passed, exhaustive, 6u * 65536u);
        return 1;
    }
    printf("world-map weighted encounter choice checks: %u selected + %u exhaustive raw words passed across six totals\n",
           passed, exhaustive);
    free(bus.bytes);
    return 0;
}
