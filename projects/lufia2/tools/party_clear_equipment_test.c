#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "lufia2/party.h"

enum {
    ADDRESS_MASK = 0x00ffffffu,
    WRAM = 0x7e0000u,
    PARTY_RECORD = WRAM + 0x1000u,
    PARTY_EQUIPMENT = 0x66u,
    EQUIPMENT_SLOT_COUNT = 6u,
    EQUIPMENT_MEMBER_DP = 0x2au,
    PARTY_RECORD_POINTER_TABLE = 0x859ebau,
    PACKED_COUNT_BASE = 0x7ff080u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint32_t canonical_address(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) &&
        offset < 0x2000u)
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

static uint16_t read_u16(const TestBus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[canonical_address(address)] |
        ((uint16_t)bus->bytes[canonical_address(address + 1u)] << 8));
}

static void write_u16(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[canonical_address(address)] = (uint8_t)value;
    bus->bytes[canonical_address(address + 1u)] = (uint8_t)(value >> 8);
}

static int fail(const char *label, unsigned index,
                uint32_t got, uint32_t expected) {
    fprintf(stderr, "%s index=%u got=%u expected=%u\n",
            label, index, got, expected);
    return 1;
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    uint8_t expected_counts[512] = {0};
    unsigned checks = 0u;
    for (unsigned member = 0u; member < 7u; ++member) {
        const uint16_t record = (uint16_t)(0x1000u + member * 0x00beu);
        write_u16(&bus, PARTY_RECORD_POINTER_TABLE + 2u * member, record);
        write_u16(&bus, EQUIPMENT_MEMBER_DP, record);
        const unsigned base_id = member * 4u;
        const uint16_t equipped[EQUIPMENT_SLOT_COUNT] = {
            (uint16_t)(base_id + 1u), 0u, (uint16_t)(base_id + 2u),
            (uint16_t)(base_id + 1u), (uint16_t)(0x0200u | (base_id + 3u)), 0u
        };
        for (unsigned slot = 0u; slot < EQUIPMENT_SLOT_COUNT; ++slot) {
            write_u16(&bus, PARTY_RECORD + record - 0x1000u + PARTY_EQUIPMENT + 2u * slot,
                      equipped[slot]);
            expected_counts[equipped[slot] & 0x01ffu]++;
        }
        cpu.accumulator = (uint16_t)member;
        const Lufia2ExecutionResult result = Lufia2PartyClearEquipment(&memory, &cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82fd3cu)
            return fail("clear equipment flow", member, result.pc, 0x82fd3cu);
        ++checks;
        for (unsigned slot = 0u; slot < EQUIPMENT_SLOT_COUNT; ++slot) {
            const uint32_t slot_address = PARTY_RECORD + record - 0x1000u +
                PARTY_EQUIPMENT + 2u * slot;
            const uint16_t got = read_u16(&bus, slot_address);
            if (got != 0u)
                return fail("cleared slot", member * EQUIPMENT_SLOT_COUNT + slot, got, 0u);
            ++checks;
        }
    }
    for (unsigned item_id = 0u; item_id < 512u; item_id += 2u) {
        const uint8_t expected = (uint8_t)(expected_counts[item_id] |
            (expected_counts[item_id + 1u] << 4u));
        const uint8_t got = bus.bytes[canonical_address(PACKED_COUNT_BASE + item_id / 2u)];
        if (got != expected)
            return fail("packed counter byte", item_id / 2u, got, expected);
        ++checks;
    }
    printf("clear equipment checks=%u\n", checks);
    free(bus.bytes);
    return 0;
}
