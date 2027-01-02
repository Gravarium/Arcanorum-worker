#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "lufia2/party.h"

enum {
    ADDRESS_MASK = 0x00ffffffu,
    MEMBER = 0x9709fau,
    LEVEL = 0x9709feu,
    EXPERIENCE = 0x970a2au,
    START_STEP = 0x97b99eu,
    EXPERIENCE_CAP = 9999999u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[address & ADDRESS_MASK];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & ADDRESS_MASK] = value;
}

static uint32_t read_u24(const TestBus *bus, uint32_t address) {
    return (uint32_t)bus->bytes[address] |
           ((uint32_t)bus->bytes[address + 1u] << 8) |
           ((uint32_t)bus->bytes[address + 2u] << 16);
}

static int fail(const char *label, unsigned level, uint32_t got,
                uint32_t expected) {
    fprintf(stderr, "%s level=%u got=%u expected=%u\n",
            label, level, got, expected);
    return 1;
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    unsigned checks = 0u;

    bus.bytes[MEMBER] = 0u;
    for (unsigned level = 0x62u; level <= 0xffu; ++level) {
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0x7eu;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        cpu.stack = 0x1ff0u;
        cpu.x = 0x3456u;
        bus.bytes[LEVEL] = (uint8_t)level;
        bus.bytes[EXPERIENCE] = 0u;
        bus.bytes[EXPERIENCE + 1u] = 0u;
        bus.bytes[EXPERIENCE + 2u] = 0u;

        Lufia2ExecutionResult result =
            Lufia2PartyExperienceForLevel(&memory, &cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED)
            return fail("routine flow", level, result.flow,
                        LUFIA2_EXECUTION_RETURNED);
        ++checks;
        const uint32_t experience = read_u24(&bus, EXPERIENCE);
        if (experience != EXPERIENCE_CAP)
            return fail("capped experience", level, experience,
                        EXPERIENCE_CAP);
        ++checks;
        if (cpu.x != 0x3456u)
            return fail("restored X", level, cpu.x, 0x3456u);
        ++checks;
        if (cpu.data_bank != 0x7eu)
            return fail("restored DB", level, cpu.data_bank, 0x7eu);
        ++checks;
        if (cpu.stack != 0x1ff0u)
            return fail("restored stack", level, cpu.stack, 0x1ff0u);
        ++checks;
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    cpu.x = 0x4567u;
    bus.bytes[LEVEL] = 1u;
    /* Big-endian start step $1400 is read then byte-exchanged by the routine. */
    bus.bytes[START_STEP] = 0x14u;
    bus.bytes[START_STEP + 1u] = 0u;
    Lufia2ExecutionResult first_level =
        Lufia2PartyExperienceForLevel(&memory, &cpu);
    if (first_level.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("level-one flow", 1u, first_level.flow,
                    LUFIA2_EXECUTION_RETURNED);
    ++checks;
    if (read_u24(&bus, EXPERIENCE) != 10u)
        return fail("level-one fixed-point result", 1u,
                    read_u24(&bus, EXPERIENCE), 10u);
    ++checks;
    if (cpu.x != 0x4567u || cpu.data_bank != 0x7eu || cpu.stack != 0x1ff0u)
        return fail("level-one restored state", 1u, cpu.x, 0x4567u);
    checks += 3u;

    printf("party experience cap test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
