#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/party.h"
#include "core/cpu_internal.h"

enum {
    BUS_SIZE = 1 << 24,
    WORK_LEVEL = 0x10edu,
    EXPERIENCE_STEP = 0x09d5u,
    LEVEL_START_EXPERIENCE = 0x113eu,
    LEVEL_EXPERIENCE = 0x1141u,
    GROWTH_FACTORS = 0x8ee4cbu,
    MAX_EXPERIENCE = 9999999u,
    CAPPED_LEVEL = 98u
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiplier_a;
    uint8_t multiplier_b;
} Bus;

typedef struct ChildContext { const Lufia2Memory *memory; } ChildContext;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return 0x7e0000u + offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    const uint16_t offset = (uint16_t)address;
    if (offset == 0x4216u)
        return (uint8_t)((uint16_t)bus->multiplier_a * bus->multiplier_b);
    if (offset == 0x4217u)
        return (uint8_t)(((uint16_t)bus->multiplier_a * bus->multiplier_b) >> 8);
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    const uint16_t offset = (uint16_t)address;
    if (offset == 0x4202u) bus->multiplier_a = value;
    if (offset == 0x4203u) bus->multiplier_b = value;
    bus->bytes[Canonical(address)] = value;
}

static uint32_t Read24(const Bus *bus, uint32_t address) {
    return (uint32_t)bus->bytes[Canonical(address)] |
        ((uint32_t)bus->bytes[Canonical(address + 1u)] << 8) |
        ((uint32_t)bus->bytes[Canonical(address + 2u)] << 16);
}

static uint32_t ReferenceThreshold(const Bus *bus, unsigned level) {
    uint32_t step = 20u << 8;
    uint32_t experience = 0u;
    for (unsigned current = 1u; current <= level; ++current) {
        experience = (experience + ((step >> 8) & 0x00ffffffu)) & 0x00ffffffu;
        if (experience >= MAX_EXPERIENCE) experience = MAX_EXPERIENCE;
        const unsigned factor_index = (current + 1u) >> 3;
        const uint8_t multiplier = (uint8_t)(bus->bytes[Canonical(GROWTH_FACTORS + factor_index)] + 1u);
        step += (uint32_t)(((uint64_t)step * multiplier) >> 8);
    }
    return (experience - 10u) & 0x00ffffffu;
}

static uint8_t RunAdvance(void *context, Lufia2CpuState *cpu, uint32_t target,
                          uint32_t site, uint8_t frame_size) {
    (void)site;
    (void)frame_size;
    ChildContext *child = context;
    if (target != 0x82ceabu) return 0u;
    const Lufia2ExecutionResult result =
        Lufia2CapsuleAdvanceExperienceStep(child->memory, cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED) return 0u;
    SimulateRtsFrame(child->memory, cpu);
    return 1u;
}

static int Check(bool ok, unsigned level, const char *label,
                 uint32_t got, uint32_t expected) {
    if (ok) return 0;
    fprintf(stderr, "%s level=%u got=%u expected=%u\n",
            label, level, got, expected);
    return 1;
}

static int CheckRange(const Lufia2Memory *memory, Bus *bus, unsigned level,
                      uint8_t factor, unsigned *checks) {
    memset(bus->bytes + 0x7e0000u, 0, 0x2000u);
    bus->multiplier_a = 0u;
    bus->multiplier_b = 0u;
    Write(bus, WORK_LEVEL, (uint8_t)level);
    for (unsigned j = 0u; j < 16u; ++j)
        Write(bus, GROWTH_FACTORS + j, factor);
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result =
        Lufia2CapsuleExperienceRange(memory, &cpu);
    const uint32_t expected_start = level <= 1u ? 0u :
        (level - 1u >= CAPPED_LEVEL ? MAX_EXPERIENCE :
         ReferenceThreshold(bus, level - 1u));
    const uint32_t expected_current = level >= CAPPED_LEVEL ? MAX_EXPERIENCE :
        ReferenceThreshold(bus, level);
    int failures = 0;
    failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED, level,
                      "range flow", (uint32_t)result.flow,
                      LUFIA2_EXECUTION_RETURNED);
    failures |= Check(Read(bus, WORK_LEVEL) == level, level,
                      "range level restored", Read(bus, WORK_LEVEL), level);
    failures |= Check(Read24(bus, LEVEL_START_EXPERIENCE) == expected_start, level,
                      "range start threshold", Read24(bus, LEVEL_START_EXPERIENCE),
                      expected_start);
    failures |= Check(Read24(bus, LEVEL_EXPERIENCE) == expected_current, level,
                      "range current threshold", Read24(bus, LEVEL_EXPERIENCE),
                      expected_current);
    failures |= Check(cpu.stack == 0x1ff0u, level,
                      "range stack restored", cpu.stack, 0x1ff0u);
    *checks += 5u;
    return failures;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    ChildContext child = {&memory};
    const unsigned levels[] = {1u, 2u, 6u, 7u, 8u, 15u, 18u, 19u,
                               20u, 21u, 32u, 64u, 97u, 98u, 99u, 255u};
    const uint8_t factors[] = {0u, 254u};
    unsigned checks = 0u;
    int failures = 0;

    for (size_t f = 0u; f < sizeof factors / sizeof factors[0]; ++f) {
        for (size_t i = 0u; i < sizeof levels / sizeof levels[0]; ++i) {
            const unsigned level = levels[i];
            memset(bus.bytes + 0x7e0000u, 0, 0x2000u);
            bus.multiplier_a = 0u;
            bus.multiplier_b = 0u;
            Write(&bus, WORK_LEVEL, (uint8_t)level);
            for (unsigned j = 0u; j < 16u; ++j)
                Write(&bus, GROWTH_FACTORS + j, factors[f]);

            Lufia2CpuState cpu;
            memset(&cpu, 0, sizeof(cpu));
            cpu.program_bank = 0x82u;
            cpu.data_bank = 0x7eu;
            cpu.stack = 0x1ff0u;
            cpu.accumulator_is_8_bit = 1u;

            const Lufia2ExecutionResult result =
                Lufia2CapsuleBuildLevelExperience(&memory, &cpu, RunAdvance, &child);
            uint32_t expected = ReferenceThreshold(&bus, level);
            if (level >= CAPPED_LEVEL) expected = MAX_EXPERIENCE;
            const uint32_t got = Read24(&bus, LEVEL_EXPERIENCE);
            failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED, level,
                              "threshold flow", (uint32_t)result.flow,
                              LUFIA2_EXECUTION_RETURNED);
            failures |= Check(got == expected, level, "threshold value", got, expected);
            failures |= Check(Read(&bus, WORK_LEVEL) == level, level,
                              "work level restored", Read(&bus, WORK_LEVEL), level);
            failures |= Check(cpu.stack == 0x1ff0u, level,
                              "stack restored", cpu.stack, 0x1ff0u);
            checks += 4u;
            if (failures) break;
        }
        if (failures) break;
    }
    const unsigned range_levels[] = {1u, 2u, 7u, 8u, 19u, 20u, 97u, 98u, 99u, 255u};
    for (size_t f = 0u; !failures && f < sizeof factors / sizeof factors[0]; ++f) {
        for (size_t i = 0u; !failures && i < sizeof range_levels / sizeof range_levels[0]; ++i)
            failures |= CheckRange(&memory, &bus, range_levels[i], factors[f], &checks);
    }
    if (!failures && Read24(&bus, LEVEL_EXPERIENCE) != MAX_EXPERIENCE)
        failures |= Check(false, 255u, "final capped threshold",
                          Read24(&bus, LEVEL_EXPERIENCE), MAX_EXPERIENCE);
    free(bus.bytes);
    if (failures) return 1;
    printf("capsule experience threshold checks: %u passed (%zu threshold, %zu range cases)\n",
           checks,
           sizeof levels / sizeof levels[0] * sizeof factors / sizeof factors[0],
           sizeof range_levels / sizeof range_levels[0] * sizeof factors / sizeof factors[0]);
    return 0;
}
