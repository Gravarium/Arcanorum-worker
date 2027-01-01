#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "lufia2/item.h"
#include "lufia2/menu.h"

enum {
    PACKED_COUNT_BASE = 0x7ff080u,
    SHOP_OWNED_ITEM_LIST = 0x7e97e0u,
    SHOP_OWNED_ITEM_COUNT = 0x7e93d0u
};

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

static int ReadCount(const Lufia2Memory *memory, Lufia2CpuState *cpu,
                     unsigned item_id, unsigned expected) {
    cpu->x = (uint16_t)item_id;
    const Lufia2ExecutionResult result = Lufia2MenuCountOwnedItem(memory, cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || cpu->accumulator != expected) {
        fprintf(stderr, "read item=%u flow=%u got=%u expected=%u\n",
                item_id, (unsigned)result.flow, cpu->accumulator, expected);
        return 1;
    }
    return 0;
}

static uint16_t ReadWord(const TestBus *bus, unsigned address) {
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}

static int ExpectWord(const TestBus *bus, const char *label,
                      unsigned address, uint16_t expected) {
    const uint16_t actual = ReadWord(bus, address);
    if (actual == expected)
        return 0;
    fprintf(stderr, "%s got=%04X expected=%04X\n", label, actual, expected);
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
    if (ReadCount(&memory, &cpu, 0u, 0u))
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

    for (unsigned index = 0u; index < 256u; ++index)
        bus.bytes[PACKED_COUNT_BASE + index] = 0u;
    bus.bytes[PACKED_COUNT_BASE] = 0x35u; /* item 0: hidden count 5; item 1: count 3 */
    bus.bytes[PACKED_COUNT_BASE + 2u] = 0xc0u; /* item 5: count 12 */
    bus.bytes[PACKED_COUNT_BASE + 255u] = 0x02u; /* item 510: count 2 */
    if (ReadCount(&memory, &cpu, 1u, 3u))
        return 1;
    ++checks;

    const uint16_t before_list_stack = cpu.stack;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult list =
        Lufia2MenuBuildOwnedItemList(&memory, &cpu);
    if (list.flow != LUFIA2_EXECUTION_RETURNED) {
        fprintf(stderr, "owned-item list flow got=%u expected=%u\n",
                (unsigned)list.flow, (unsigned)LUFIA2_EXECUTION_RETURNED);
        return 1;
    }
    if (ExpectWord(&bus, "first owned item packs count and id",
                   SHOP_OWNED_ITEM_LIST, 0x0601u) ||
        ExpectWord(&bus, "second owned item packs count and id",
                   SHOP_OWNED_ITEM_LIST + 2u, 0x1805u) ||
        ExpectWord(&bus, "maximum even item id packs count",
                   SHOP_OWNED_ITEM_LIST + 4u, 0x05feu) ||
        ExpectWord(&bus, "owned-item list terminator",
                   SHOP_OWNED_ITEM_LIST + 6u, 0u) ||
        ExpectWord(&bus, "owned-item list entry count",
                   SHOP_OWNED_ITEM_COUNT, 3u) ||
        cpu.stack != before_list_stack) {
        if (cpu.stack != before_list_stack)
            fprintf(stderr, "owned-item list stack got=%04X expected=%04X\n",
                    cpu.stack, before_list_stack);
        return 1;
    }
    checks += 6u;

    cpu.accumulator_is_8_bit = 0u;
    for (unsigned byte = 0u; byte < 256u; ++byte) {
        const unsigned low = (byte * 7u + 3u) & 0x0fu;
        const unsigned high = (byte * 11u + 5u) & 0x0fu;
        bus.bytes[PACKED_COUNT_BASE + byte] = (uint8_t)(low | (high << 4u));
        const unsigned even_id = byte * 2u;
        const unsigned odd_id = even_id + 1u;
        if (ReadCount(&memory, &cpu, even_id, even_id == 0u ? 0u : low) ||
            ReadCount(&memory, &cpu, odd_id, high))
            return 1;
        checks += 2u;
    }
    for (unsigned item_id = 512u; item_id < 1024u; ++item_id) {
        const unsigned base_id = item_id - 512u;
        const uint8_t packed = bus.bytes[PACKED_COUNT_BASE + base_id / 2u];
        const unsigned count = (base_id & 1u) ? (packed >> 4u) : (packed & 0x0fu);
        if (ReadCount(&memory, &cpu, item_id, base_id == 0u ? 0u : count))
            return 1;
        ++checks;
    }
    for (unsigned amount = 0u; amount < 256u; ++amount) {
        for (unsigned old_count = 0u; old_count < 16u; ++old_count) {
            const unsigned even_id = 20u;
            const unsigned odd_id = 21u;
            const unsigned low_before = old_count;
            const unsigned high_before = 15u - old_count;
            const unsigned bounded_amount = amount < 15u ? amount : 15u;
            const unsigned low_after = low_before + bounded_amount < 15u
                ? low_before + bounded_amount : 15u;
            const unsigned high_after = high_before + bounded_amount < 15u
                ? high_before + bounded_amount : 15u;
            bus.bytes[PACKED_COUNT_BASE + even_id / 2u] =
                (uint8_t)(low_before | (high_before << 4u));
            if (Increment(&memory, &cpu, even_id, amount) ||
                ExpectByte(&bus, "exhaustive even increment",
                           PACKED_COUNT_BASE + even_id / 2u,
                           (uint8_t)(low_after | (high_before << 4u))))
                return 1;
            bus.bytes[PACKED_COUNT_BASE + odd_id / 2u] =
                (uint8_t)(low_before | (high_before << 4u));
            if (Increment(&memory, &cpu, odd_id, amount) ||
                ExpectByte(&bus, "exhaustive odd increment",
                           PACKED_COUNT_BASE + odd_id / 2u,
                           (uint8_t)(low_before | (high_after << 4u))))
                return 1;
            checks += 2u;
        }
    }

    printf("item packed count test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
