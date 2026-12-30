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
    SERIALIZED_END = 0x0410u,
    TAIL_FIRST = 0x0411u,
    TAIL_LAST = 0x0434u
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
    for (unsigned offset = TAIL_FIRST; offset <= TAIL_LAST; ++offset) {
        bus.bytes[SOURCE + offset] = 1u;
        const uint16_t changed = checksum(&memory, &cpu, &bus);
        if (changed == baseline)
            return fail("checksum includes tail byte", offset, changed, baseline ^ 1u);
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

    printf("save record checksum tail test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
