#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "lufia2/party.h"

enum {
    ADDRESS_MASK = 0x00ffffffu,
    WRAM = 0x7e0000u,
    RECORD = WRAM + 0x1000u,
    MEMBER_INDEX = WRAM + 0x09fau,
    EXPERIENCE_WORK = WRAM + 0x0a2au,
    RECORD_LEVEL = 0x0eu,
    RECORD_EXPERIENCE = 0x5fu,
    RECORD_THRESHOLD = 0x62u,
    TABLE_POINTER = 0x859ebau,
    NEXT_LEVEL = 0x62u,
    MAX_LEVEL = 0x63u,
    EXPERIENCE_CAP = 9999999u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint32_t canonical_address(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (bank >= 0x80u && bank <= 0xbfu && offset < 0x2000u)
        return WRAM + offset;
    return address & ADDRESS_MASK;
}

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[canonical_address(address)];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[canonical_address(address)] = value;
}

static void write_u24(TestBus *bus, uint32_t address, uint32_t value) {
    for (unsigned i = 0u; i < 3u; ++i)
        bus->bytes[canonical_address(address + i)] = (uint8_t)(value >> (8u * i));
}

static uint32_t read_u24(const TestBus *bus, uint32_t address) {
    uint32_t value = 0u;
    for (unsigned i = 0u; i < 3u; ++i)
        value |= (uint32_t)bus->bytes[canonical_address(address + i)] << (8u * i);
    return value;
}

static int fail(const char *label, unsigned case_id, uint32_t got,
                uint32_t expected) {
    fprintf(stderr, "%s case=%u got=%u expected=%u\n",
            label, case_id, got, expected);
    return 1;
}

static void put_record_level(TestBus *bus, uint8_t level) {
    bus->bytes[RECORD + RECORD_LEVEL] = level;
}

static void put_record_experience(TestBus *bus, uint32_t experience) {
    write_u24(bus, RECORD + RECORD_EXPERIENCE, experience);
}

static void put_cached_threshold(TestBus *bus, uint32_t threshold) {
    write_u24(bus, RECORD + RECORD_THRESHOLD, threshold);
}

static int run_case(const Lufia2Memory *memory, TestBus *bus, unsigned case_id,
                    uint8_t level, uint32_t experience, uint32_t cached,
                    uint8_t expected_result, uint8_t expected_level,
                    uint32_t expected_cache) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    bus->bytes[MEMBER_INDEX] = 0u;
    put_record_level(bus, level);
    put_record_experience(bus, experience);
    put_cached_threshold(bus, cached);

    Lufia2ExecutionResult result = Lufia2PartyLevelUpCheck(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("routine flow", case_id, result.flow,
                    LUFIA2_EXECUTION_RETURNED);
    if ((uint8_t)cpu.accumulator != expected_result)
        return fail("result code", case_id, (uint8_t)cpu.accumulator,
                    expected_result);
    if (bus->bytes[RECORD + RECORD_LEVEL] != expected_level)
        return fail("record level", case_id,
                    bus->bytes[RECORD + RECORD_LEVEL], expected_level);
    if (read_u24(bus, RECORD + RECORD_THRESHOLD) != expected_cache)
        return fail("record threshold cache", case_id,
                    read_u24(bus, RECORD + RECORD_THRESHOLD), expected_cache);
    if (read_u24(bus, EXPERIENCE_WORK) != EXPERIENCE_CAP)
        return fail("computed cap threshold", case_id,
                    read_u24(bus, EXPERIENCE_WORK), EXPERIENCE_CAP);
    if (cpu.stack != 0x1ff0u || cpu.data_bank != 0x7eu)
        return fail("restored stack/data bank", case_id, cpu.stack, 0x1ff0u);
    return 0;
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    bus.bytes[TABLE_POINTER] = 0x00u;
    bus.bytes[TABLE_POINTER + 1u] = 0x10u;
    unsigned checks = 0u;

    if (run_case(&memory, &bus, 0u, NEXT_LEVEL, 0u, 0u,
                 2u, NEXT_LEVEL, 0u)) return 1;
    checks += 6u;
    if (run_case(&memory, &bus, 1u, NEXT_LEVEL, EXPERIENCE_CAP - 1u,
                 EXPERIENCE_CAP, 0u, NEXT_LEVEL, EXPERIENCE_CAP)) return 1;
    checks += 6u;
    if (run_case(&memory, &bus, 2u, NEXT_LEVEL, EXPERIENCE_CAP,
                 EXPERIENCE_CAP, 1u, MAX_LEVEL, EXPERIENCE_CAP)) return 1;
    checks += 6u;
    if (run_case(&memory, &bus, 3u, MAX_LEVEL, EXPERIENCE_CAP,
                 EXPERIENCE_CAP, 0u, MAX_LEVEL, EXPERIENCE_CAP)) return 1;
    checks += 6u;

    printf("party level-up check test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
