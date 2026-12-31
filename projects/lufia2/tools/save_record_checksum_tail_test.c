#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "lufia2/system.h"

enum {
    CHECKSUM_DP = 0x22u,
    LENGTH_DP = 0x26u,
    SOURCE_DP = 0x2au,
    SOURCE = 0x7e3bc8u,
    LENGTH = 0x0435u,
};

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint16_t checksum(const Lufia2Memory *memory, Lufia2CpuState *cpu,
                         TestBus *bus) {
    bus->bytes[LENGTH_DP] = (uint8_t)LENGTH;
    bus->bytes[LENGTH_DP + 1u] = (uint8_t)(LENGTH >> 8);
    Lufia2ExecutionResult result = Lufia2SaveRecordChecksum(memory, cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED) {
        fprintf(stderr, "checksum flow=%u pc=%06x\n", result.flow, result.pc);
        exit(3);
    }
    return (uint16_t)(bus->bytes[CHECKSUM_DP] |
                      ((uint16_t)bus->bytes[CHECKSUM_DP + 1u] << 8));
}

static int fail(const char *label, unsigned index, unsigned got,
                unsigned expected) {
    fprintf(stderr, "%s index=%u got=%u expected=%u\n",
            label, index, got, expected);
    return 1;
}

static uint16_t reference_checksum(const uint8_t *payload, unsigned length) {
    uint16_t accumulator = 0u;
    uint8_t carry = 1u;
    while (length != 0u) {
        --length;
        const uint16_t sum = (uint16_t)(accumulator & 0xffu) +
                             payload[length] + carry;
        accumulator = (uint16_t)((accumulator & 0xff00u) | (sum & 0xffu));
        carry = (uint8_t)(sum >> 8);
        accumulator = (uint16_t)((accumulator << 8) | (accumulator >> 8));
    }
    accumulator = (uint16_t)((accumulator << 8) | (accumulator >> 8));
    const uint16_t final_sum = (uint16_t)(accumulator & 0xffu) + carry;
    return (uint16_t)((accumulator & 0xff00u) | (final_sum & 0xffu));
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.accumulator = 0x6a35u;
    cpu.x = 0x4567u;
    cpu.y = 0x89abu;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    bus.bytes[SOURCE_DP] = (uint8_t)SOURCE;
    bus.bytes[SOURCE_DP + 1u] = (uint8_t)(SOURCE >> 8);
    bus.bytes[SOURCE_DP + 2u] = (uint8_t)(SOURCE >> 16);

    const uint16_t original_a = cpu.accumulator;
    const uint16_t original_x = cpu.x;
    const uint16_t original_y = cpu.y;
    const uint16_t original_stack = cpu.stack;
    const uint8_t original_db = cpu.data_bank;
    unsigned checks = 0u;
    const uint16_t baseline = checksum(&memory, &cpu, &bus);
    for (unsigned offset = 0u; offset < LENGTH; ++offset) {
        bus.bytes[SOURCE + offset] = 1u;
        const uint16_t changed = checksum(&memory, &cpu, &bus);
        if (changed == baseline)
            return fail("checksum includes payload byte", offset, changed, baseline ^ 1u);
        bus.bytes[SOURCE + offset] = 0u;
        ++checks;
    }
    if (cpu.accumulator != original_a)
        return fail("restore accumulator", cpu.accumulator, original_a, original_a);
    if (cpu.x != original_x)
        return fail("restore X", cpu.x, original_x, original_x);
    if (cpu.y != original_y)
        return fail("restore Y", cpu.y, original_y, original_y);
    if (cpu.stack != original_stack)
        return fail("restore stack", cpu.stack, original_stack, original_stack);
    if (cpu.data_bank != original_db)
        return fail("restore DB", cpu.data_bank, original_db, original_db);
    checks += 5u;

    /* Compare the source-executed routine with a byte/ADC/XBA reference on
     * carry-heavy and deterministic nonzero payloads. */
    for (unsigned pattern = 0u; pattern < 36u; ++pattern) {
        uint32_t state = 0x9e3779b9u ^ (pattern * 0x45d9f3bu);
        for (unsigned offset = 0u; offset < LENGTH; ++offset) {
            uint8_t value;
            if (pattern == 0u)
                value = 0xffu;
            else if (pattern == 1u)
                value = (uint8_t)offset;
            else if (pattern == 2u)
                value = (uint8_t)(offset * 37u + 0x55u);
            else {
                state = state * 1664525u + 1013904223u;
                value = (uint8_t)(state >> 24);
            }
            bus.bytes[SOURCE + offset] = value;
        }
        const uint16_t expected = reference_checksum(&bus.bytes[SOURCE], LENGTH);
        const uint16_t actual = checksum(&memory, &cpu, &bus);
        if (actual != expected)
            return fail("checksum matches byte ADC/XBA reference", pattern,
                        actual, expected);
        ++checks;
    }

    printf("save record checksum payload test: %u checks passed (%u byte offsets, 36 reference patterns)\n",
           checks, LENGTH);
    free(bus.bytes);
    return 0;
}
