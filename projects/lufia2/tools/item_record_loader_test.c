#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lufia2/item.h"

enum {
    ITEM_ID = 0x0a06u,
    RECORD_BUFFER = 0x0b77u,
    ITEM_FIELDS = 0x0b84u,
    ITEM_NAME = 0x0b77u,
    FIXTURE_ITEM = 0x0020u,
    ITEM_POINTER_TABLE = 0x96cf69u,
    ITEM_NAME_TABLE = 0x9ec7e8u,
    RECORD_ADDRESS = 0x96d000u,
    RECORD_OFFSET = 0xd000u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint32_t bus_address(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (bank >= 0x80u && bank <= 0xbfu && offset < 0x2000u)
        return offset;
    return address;
}

static uint8_t read_byte(void *context, uint32_t address) {
    const TestBus *bus = context;
    return bus->bytes[bus_address(address)];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[bus_address(address)] = value;
}

static void write16(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}

static uint16_t read16(const TestBus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}

static int fail(const char *label, unsigned got, unsigned expected) {
    fprintf(stderr, "%s got=%u expected=%u\n", label, got, expected);
    return 1;
}

static void reset_fixture(TestBus *bus, Lufia2CpuState *cpu,
                          const uint8_t masks[4], const uint16_t words[32]) {
    const uint32_t pointer_address = ITEM_POINTER_TABLE + 2u * FIXTURE_ITEM;
    const uint32_t name_address = ITEM_NAME_TABLE + 12u * FIXTURE_ITEM;
    static const uint8_t name[12] = {
        'I', 'T', 'E', 'M', ' ', 'L', 'O', 'A', 'D', 'E', 'R', ' '
    };

    memset(bus->bytes, 0, 1u << 24);
    write16(bus, pointer_address, (uint16_t)(RECORD_OFFSET - 0xcf69u));
    for (unsigned i = 0; i < sizeof(name); ++i)
        bus->bytes[name_address + i] = name[i];
    for (unsigned i = 0; i < 9u; ++i)
        bus->bytes[RECORD_ADDRESS + i] = (uint8_t)(0x30u + i);
    for (unsigned i = 0; i < 4u; ++i)
        bus->bytes[RECORD_ADDRESS + 9u + i] = masks[i];
    unsigned packed = 0u;
    for (unsigned mask = 0; mask < 4u; ++mask) {
        for (unsigned bit = 0; bit < 8u; ++bit) {
            if ((masks[mask] & (1u << bit)) != 0u)
                write16(bus, RECORD_ADDRESS + 13u + 2u * packed++, words[8u * mask + bit]);
        }
    }
    bus->bytes[ITEM_ID] = (uint8_t)FIXTURE_ITEM;
    bus->bytes[ITEM_ID + 1u] = 0u;
    memset(cpu, 0, sizeof(*cpu));
    cpu->program_bank = 0x81u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->stack = 0x1ff0u;
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    uint16_t words[32];
    unsigned checks = 0u;

    for (unsigned i = 0; i < 32u; ++i)
        words[i] = (uint16_t)(0x4100u + 0x31u * i);

    const uint8_t empty_masks[4] = {0u, 0u, 0u, 0u};
    reset_fixture(&bus, &cpu, empty_masks, words);
    Lufia2ExecutionResult result = Lufia2LoadItemRecord(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("empty mask load flow", result.flow, LUFIA2_EXECUTION_RETURNED);
    if (cpu.stack != 0x1ff0u || cpu.data_bank != 0u)
        return fail("empty mask caller state", cpu.stack, 0x1ff0u);
    for (unsigned i = 0; i < 9u; ++i) {
        if (bus.bytes[ITEM_FIELDS + i] != 0x30u + i)
            return fail("direct record byte", bus.bytes[ITEM_FIELDS + i], 0x30u + i);
        ++checks;
    }
    if (memcmp(&bus.bytes[ITEM_NAME], "ITEM LOADER", 11u) != 0)
        return fail("12-byte item name prefix", bus.bytes[ITEM_NAME], 'I');
    if (bus.bytes[ITEM_NAME + 12u] != 0u)
        return fail("item name terminator", bus.bytes[ITEM_NAME + 12u], 0u);
    checks += 3u;

    const uint8_t one_per_mask[4] = {0x01u, 0x01u, 0x01u, 0x01u};
    reset_fixture(&bus, &cpu, one_per_mask, words);
    result = Lufia2LoadItemRecord(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("single-bit mask load flow", result.flow, LUFIA2_EXECUTION_RETURNED);
    for (unsigned mask = 0; mask < 4u; ++mask) {
        const unsigned slot = mask * 8u;
        const uint16_t got = read16(&bus, ITEM_FIELDS + 9u + 2u * slot);
        if (got != words[slot])
            return fail("single bit decoded slot", got, words[slot]);
        ++checks;
    }

    const uint8_t sparse_masks[4] = {0x80u, 0x04u, 0x20u, 0x01u};
    reset_fixture(&bus, &cpu, sparse_masks, words);
    result = Lufia2LoadItemRecord(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("sparse mask load flow", result.flow, LUFIA2_EXECUTION_RETURNED);
    const unsigned slots[] = {7u, 10u, 21u, 24u};
    for (unsigned i = 0; i < sizeof(slots) / sizeof(slots[0]); ++i) {
        const uint16_t got = read16(&bus, ITEM_FIELDS + 9u + 2u * slots[i]);
        if (got != words[slots[i]])
            return fail("sparse decoded slot", got, words[slots[i]]);
        ++checks;
    }

    const uint8_t full_masks[4] = {0xffu, 0xffu, 0xffu, 0xffu};
    reset_fixture(&bus, &cpu, full_masks, words);
    result = Lufia2LoadItemRecord(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("full mask load flow", result.flow, LUFIA2_EXECUTION_RETURNED);
    for (unsigned slot = 0; slot < 32u; ++slot) {
        const uint16_t got = read16(&bus, ITEM_FIELDS + 9u + 2u * slot);
        if (got != words[slot])
            return fail("full decoded slot", got, words[slot]);
        ++checks;
    }

    for (unsigned mask = 0; mask < 4u; ++mask)
        bus.bytes[RECORD_ADDRESS + 9u + mask] = 0u;
    result = Lufia2LoadItemRecord(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("repeat empty mask load flow", result.flow, LUFIA2_EXECUTION_RETURNED);
    for (unsigned slot = 0; slot < 32u; ++slot) {
        const uint16_t expected = slot < 16u ? 0u : words[slot];
        const uint16_t got = read16(&bus, ITEM_FIELDS + 9u + 2u * slot);
        if (got != expected)
            return fail("repeat-load optional slot", got, expected);
        ++checks;
    }
    printf("item record loader test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
