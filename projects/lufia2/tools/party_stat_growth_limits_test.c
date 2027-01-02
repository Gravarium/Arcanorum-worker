#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "lufia2/party.h"

enum {
    ADDRESS_MASK = 0x00ffffffu,
    MEMBER_RECORD = 0x001000u,
    RECORD_STATS = MEMBER_RECORD + 0x51u,
    CAPS = 0x970a1cu,
    GAINS = 0x970a38u,
    STAT_COUNT = 7u,
    RANDOM_COUNT = 7u,
    GROWTH_BOUNDARY = 0x81f87eu
};

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct GrowthFixture {
    TestBus *bus;
    uint16_t caps[STAT_COUNT];
    uint8_t rolls[RANDOM_COUNT];
    unsigned roll_index;
    unsigned base_calls;
} GrowthFixture;

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[address & ADDRESS_MASK];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & ADDRESS_MASK] = value;
}

static void write_u16(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & ADDRESS_MASK] = (uint8_t)value;
    bus->bytes[(address + 1u) & ADDRESS_MASK] = (uint8_t)(value >> 8);
}

static uint16_t read_u16(const TestBus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & ADDRESS_MASK] |
        ((uint16_t)bus->bytes[(address + 1u) & ADDRESS_MASK] << 8));
}

static uint8_t growth_child(void *context, Lufia2CpuState *cpu,
                            uint32_t target, uint32_t site, uint8_t frame) {
    GrowthFixture *fixture = context;
    if (frame != 3u || cpu->stack < frame) return 0u;
    cpu->program_bank = (uint8_t)(target >> 16);
    if (target == 0x81f87fu) {
        for (unsigned stat = 0u; stat < STAT_COUNT; ++stat)
            write_u16(fixture->bus, CAPS + 2u * stat, fixture->caps[stat]);
        ++fixture->base_calls;
    } else if (target == 0x808299u) {
        if (fixture->roll_index >= RANDOM_COUNT) return 0u;
        cpu->accumulator = fixture->rolls[fixture->roll_index++];
    } else {
        return 0u;
    }
    cpu->stack = (uint16_t)(cpu->stack + frame);
    cpu->program_bank = (uint8_t)(site >> 16);
    return 1u;
}

static int fail(const char *label, unsigned index, unsigned got,
                unsigned expected) {
    fprintf(stderr, "%s index=%u got=%u expected=%u\n",
            label, index, got, expected);
    return 1;
}

static void init_cpu(Lufia2CpuState *cpu) {
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x81u;
    cpu->data_bank = 0x7eu;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->stack = 0x1ff0u;
    cpu->x = MEMBER_RECORD;
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    unsigned checks = 0u;

    GrowthFixture normal = {
        .bus = &bus,
        .caps = {100u, 0u, 50u, 20u, 30u, 40u, 10u},
        .rolls = {4u, 3u, 2u, 1u, 0u, 4u, 3u}
    };
    const uint16_t before[STAT_COUNT] = {
        90u, 0u, 52u, 19u, 34u, 40u, 11u
    };
    const uint16_t expected[STAT_COUNT] = {
        103u, 0u, 52u, 21u, 34u, 40u, 14u
    };
    Lufia2CpuState cpu;
    init_cpu(&cpu);
    bus.bytes[0x97100eu] = 12u;
    for (unsigned stat = 0u; stat < STAT_COUNT; ++stat) {
        write_u16(&bus, 0x970000u + RECORD_STATS + 2u * stat, before[stat]);
    }
    Lufia2ExecutionResult result =
        Lufia2PartyStatGrowth(&memory, &cpu, growth_child, &normal);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("normal flow", 0u, result.flow, LUFIA2_EXECUTION_RETURNED);
    ++checks;
    if (normal.base_calls != 1u)
        return fail("base-stat child count", 0u, normal.base_calls, 1u);
    ++checks;
    if (normal.roll_index != RANDOM_COUNT)
        return fail("random child count", 0u, normal.roll_index, RANDOM_COUNT);
    ++checks;
    for (unsigned stat = 0u; stat < STAT_COUNT; ++stat) {
        const uint16_t got = read_u16(&bus, 0x970000u + RECORD_STATS + 2u * stat);
        if (got != expected[stat])
            return fail("applied stat", stat, got, expected[stat]);
        ++checks;
    }
    if (bus.bytes[GAINS] != 13u || bus.bytes[GAINS + 1u] != 0u ||
        bus.bytes[GAINS + 2u] != 0u || bus.bytes[GAINS + 3u] != 2u ||
        bus.bytes[GAINS + 4u] != 0u || bus.bytes[GAINS + 5u] != 0u ||
        bus.bytes[GAINS + 6u] != 3u)
        return fail("limited/zero gain bytes", 0u, bus.bytes[GAINS + 5u], 0u);
    ++checks;
    if (cpu.x != MEMBER_RECORD || cpu.data_bank != 0x7eu || cpu.stack != 0x1ff0u)
        return fail("restored CPU state", 0u, cpu.x, MEMBER_RECORD);
    checks += 3u;

    GrowthFixture near_boundary = {
        .bus = &bus,
        .caps = {100u, 20u, 30u, 40u, 50u, 60u, 70u},
        .rolls = {0u, 0u, 0u, 0u, 0u, 0u, 0u}
    };
    init_cpu(&cpu);
    for (unsigned stat = 0u; stat < STAT_COUNT; ++stat) {
        write_u16(&bus, 0x970000u + RECORD_STATS + 2u * stat,
                  stat == 0u ? 104u : near_boundary.caps[stat]);
    }
    result = Lufia2PartyStatGrowth(&memory, &cpu, growth_child, &near_boundary);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81f87du)
        return fail("four-point limited return", 0u, result.pc, 0x81f87du);
    ++checks;
    if (read_u16(&bus, 0x970000u + RECORD_STATS) != 104u || bus.bytes[GAINS] != 0u)
        return fail("four-point limited result", 0u, read_u16(&bus, 0x970000u + RECORD_STATS), 104u);
    checks += 2u;
    if (cpu.data_bank != 0x7eu || cpu.stack != 0x1ff0u || cpu.x != MEMBER_RECORD)
        return fail("four-point restored state", 0u, cpu.stack, 0x1ff0u);
    checks += 3u;

    GrowthFixture boundary = {
        .bus = &bus,
        .caps = {100u, 20u, 30u, 40u, 50u, 60u, 70u},
        .rolls = {0u, 0u, 0u, 0u, 0u, 0u, 0u}
    };
    init_cpu(&cpu);
    for (unsigned stat = 0u; stat < STAT_COUNT; ++stat) {
        write_u16(&bus, 0x970000u + RECORD_STATS + 2u * stat,
                  stat == 0u ? 105u : boundary.caps[stat]);
    }
    result = Lufia2PartyStatGrowth(&memory, &cpu, growth_child, &boundary);
    if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != GROWTH_BOUNDARY ||
        cpu.resume_pc != GROWTH_BOUNDARY)
        return fail("overshoot boundary", 0u, result.pc, GROWTH_BOUNDARY);
    ++checks;
    if (cpu.data_bank != 0x97u || cpu.stack != 0x1fedu)
        return fail("boundary intermediate state", 0u, cpu.stack, 0x1fedu);
    checks += 2u;
    if (boundary.roll_index != RANDOM_COUNT)
        return fail("boundary random count", 0u, boundary.roll_index, RANDOM_COUNT);
    ++checks;

    printf("party stat growth limits test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
