#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "lufia2/item.h"

enum { PACKED_COUNT_BASE = 0x7ff080u };

typedef struct TestBus {
    uint8_t *bytes;
} TestBus;

static uint8_t ReadByte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int ExpectByte(const TestBus *bus, const char *label,
                      uint32_t address, uint8_t expected) {
    const uint8_t actual = bus->bytes[address];
    if (actual == expected)
        return 0;
    fprintf(stderr, "%s got=%02X expected=%02X\n", label, actual, expected);
    return 1;
}

static int Increment(const Lufia2Memory *memory, Lufia2CpuState *cpu,
                     unsigned item_id, unsigned amount) {
    cpu->x = (uint16_t)item_id;
    cpu->accumulator = (uint16_t)amount;
    const Lufia2ExecutionResult result =
        Lufia2ItemIncrementPackedCount(memory, cpu);
    if (result.flow == LUFIA2_EXECUTION_RETURNED)
        return 0;
    fprintf(stderr, "increment item=%u amount=%u flow=%u\n",
            item_id, amount, (unsigned)result.flow);
    return 1;
}

static int Decrement(const Lufia2Memory *memory, Lufia2CpuState *cpu,
                     unsigned item_id, unsigned amount) {
    cpu->x = (uint16_t)item_id;
    cpu->accumulator = (uint16_t)amount;
    const Lufia2ExecutionResult result =
        Lufia2ItemDecrementPackedCount(memory, cpu);
    if (result.flow == LUFIA2_EXECUTION_RETURNED)
        return 0;
    fprintf(stderr, "decrement item=%u amount=%u flow=%u\n",
            item_id, amount, (unsigned)result.flow);
    return 1;
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes)
        return 2;

    const Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.accumulator_is_8_bit = 0u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    const uint16_t initial_stack = cpu.stack;
    unsigned checks = 0u;

    bus.bytes[PACKED_COUNT_BASE] = 0xa0u;
    if (Increment(&memory, &cpu, 0u, 3u))
        return 1;
    if (ExpectByte(&bus, "even ID uses low nibble", PACKED_COUNT_BASE, 0xa3u))
        return 1;
    ++checks;

    if (Increment(&memory, &cpu, 1u, 4u))
        return 1;
    if (ExpectByte(&bus, "odd ID uses high nibble", PACKED_COUNT_BASE, 0xe3u))
        return 1;
    ++checks;

    bus.bytes[PACKED_COUNT_BASE] = 0xaeu;
    if (Increment(&memory, &cpu, 0u, 5u))
        return 1;
    if (ExpectByte(&bus, "low nibble saturates at 15", PACKED_COUNT_BASE, 0xafu))
        return 1;
    ++checks;

    bus.bytes[PACKED_COUNT_BASE] = 0x23u;
    if (Increment(&memory, &cpu, 1u, 99u))
        return 1;
    if (ExpectByte(&bus, "amount clamps and high nibble saturates",
                   PACKED_COUNT_BASE, 0xf3u))
        return 1;
    ++checks;

    bus.bytes[PACKED_COUNT_BASE + 255u] = 0x07u;
    if (Increment(&memory, &cpu, 511u, 1u))
        return 1;
    if (ExpectByte(&bus, "maximum item ID indexes byte 255",
                   PACKED_COUNT_BASE + 255u, 0x17u))
        return 1;
    ++checks;

    bus.bytes[PACKED_COUNT_BASE + 5u] = 0x6cu;
    if (Increment(&memory, &cpu, 10u, 0u))
        return 1;
    if (ExpectByte(&bus, "zero amount preserves both nibbles",
                   PACKED_COUNT_BASE + 5u, 0x6cu))
        return 1;
    ++checks;

    bus.bytes[PACKED_COUNT_BASE] = 0xa9u;
    if (Decrement(&memory, &cpu, 0u, 4u))
        return 1;
    if (ExpectByte(&bus, "decrement subtracts selected nibble",
                   PACKED_COUNT_BASE, 0xa5u))
        return 1;
    ++checks;

    bus.bytes[PACKED_COUNT_BASE] = 0xa5u;
    if (Decrement(&memory, &cpu, 0u, 6u))
        return 1;
    if (ExpectByte(&bus, "synthetic low-nibble underflow wraps",
                   PACKED_COUNT_BASE, 0xffu))
        return 1;
    ++checks;

    if (cpu.stack != initial_stack) {
        fprintf(stderr, "stack got=%04X expected=%04X\n",
                cpu.stack, initial_stack);
        return 1;
    }
    ++checks;

    printf("item packed count test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
