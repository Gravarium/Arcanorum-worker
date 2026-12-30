#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/party.h"

enum {
    BUS_SIZE = 1 << 24,
    CAPSULE_LEVEL = 0x10edu,
    SELECTED_FORM = 0x11a4u,
    GROWTH_TABLE = 0xa6f420u,
    DP_GROWTH_SUM = 0x11u,
    STAT_COUNT = 6u,
    FORM_COUNT = 4u,
    MAX_LEVEL = 99u
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return 0x7e0000u + offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[Canonical(address)] |
        ((uint16_t)bus->bytes[Canonical(address + 1u)] << 8));
}

static uint16_t ExpectedGrowth(const Bus *bus, unsigned stat, unsigned form,
                               unsigned level) {
    uint16_t sum = 0u;
    for (unsigned counter = 1u; counter < level; ++counter) {
        const unsigned growth_group = counter / 16u;
        const unsigned table_index = stat * 8u + growth_group;
        uint8_t rate = bus->bytes[Canonical(GROWTH_TABLE + table_index)];
        if (growth_group >= form) {
            if (growth_group != form) rate >>= 1;
            rate >>= 1;
        }
        sum = (uint16_t)(sum + rate);
    }
    return (uint16_t)(sum >> 4);
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned i = 0u; i < STAT_COUNT * 8u; ++i)
        bus.bytes[Canonical(GROWTH_TABLE + i)] = (uint8_t)(29u + 43u * i);

    unsigned checks = 0u;
    int failures = 0;
    for (unsigned stat = 0u; stat < STAT_COUNT; ++stat) {
        for (unsigned form = 1u; form <= FORM_COUNT; ++form) {
            Write(&bus, SELECTED_FORM, (uint8_t)form);
            for (unsigned level = 1u; level <= MAX_LEVEL; ++level) {
                Write(&bus, CAPSULE_LEVEL, (uint8_t)level);
                Lufia2CpuState cpu;
                memset(&cpu, 0, sizeof(cpu));
                cpu.program_bank = 0x82u;
                cpu.data_bank = 0x7eu;
                cpu.stack = 0x1ff0u;
                cpu.accumulator_is_8_bit = 0u;
                cpu.index_is_8_bit = 0u;
                cpu.accumulator = (uint16_t)stat;

                const Lufia2ExecutionResult result =
                    Lufia2CapsuleAccumulateStatGrowth(&memory, &cpu);
                const uint16_t got = Read16(&bus, DP_GROWTH_SUM);
                const uint16_t expected = ExpectedGrowth(&bus, stat, form, level);
                if (result.flow != LUFIA2_EXECUTION_RETURNED || got != expected ||
                    cpu.stack != 0x1ff0u || cpu.accumulator_is_8_bit != 0u) {
                    fprintf(stderr,
                            "growth stat=%u form=%u level=%u flow=%u got=%u expected=%u stack=%04x M8=%u\n",
                            stat, form, level, (unsigned)result.flow, got, expected,
                            cpu.stack, cpu.accumulator_is_8_bit);
                    failures = 1;
                    break;
                }
                checks += 4u;
            }
            if (failures) break;
        }
        if (failures) break;
    }
    free(bus.bytes);
    if (failures) return 1;
    printf("capsule stat growth checks: %u passed (%u combinations)\n",
           checks, STAT_COUNT * FORM_COUNT * MAX_LEVEL);
    return 0;
}
