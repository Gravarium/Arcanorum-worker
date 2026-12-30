#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "lufia2/party.h"

enum {
    ADDRESS_MASK = 0x00ffffffu,
    WRAM = 0x7e0000u,
    MEMBER_RECORD = WRAM + 0x1000u,
    ITEM_RECORD = WRAM + 0x0b77u,
    DP_EQUIPMENT_MEMBER = 0x2au,
    MEMBER_MODIFIERS = 0x86u,
    ITEM_MODIFIERS = 0x1eu,
    MODIFIER_COUNT = 7u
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

static void write_u16(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[canonical_address(address)] = (uint8_t)value;
    bus->bytes[canonical_address(address + 1u)] = (uint8_t)(value >> 8);
}

static uint16_t read_u16(const TestBus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[canonical_address(address)] |
        ((uint16_t)bus->bytes[canonical_address(address + 1u)] << 8));
}

static void init_cpu(Lufia2CpuState *cpu, TestBus *bus) {
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x82u;
    cpu->data_bank = 0x7eu;
    cpu->stack = 0x1ff0u;
    write_u16(bus, DP_EQUIPMENT_MEMBER, 0x1000u);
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
    Lufia2CpuState cpu;
    unsigned checks = 0u;

    init_cpu(&cpu, &bus);
    const uint16_t base[MODIFIER_COUNT] = {
        0x0001u, 0x0100u, 0xfffeu, 0x7fffu, 0x8000u, 0x1234u, 0xffffu
    };
    const uint16_t item[MODIFIER_COUNT] = {
        0x0002u, 0x0200u, 0x0003u, 0x0001u, 0x8000u, 0xedccu, 0x0001u
    };
    const uint16_t expected[MODIFIER_COUNT] = {
        3u, 0x0300u, 1u, 0x8000u, 0u, 0u, 0u
    };
    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i) {
        write_u16(&bus, MEMBER_RECORD + MEMBER_MODIFIERS + 2u * i, base[i]);
        write_u16(&bus, ITEM_RECORD + ITEM_MODIFIERS + 2u * i, item[i]);
    }
    Lufia2ExecutionResult result =
        Lufia2PartyAccumulateEquipmentModifiers(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f76au)
        return fail("normal flow", 0u, result.pc, 0x82f76au);
    ++checks;
    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i) {
        const uint16_t got = read_u16(
            &bus, MEMBER_RECORD + MEMBER_MODIFIERS + 2u * i);
        if (got != expected[i])
            return fail("16-bit modifier sum", i, got, expected[i]);
        ++checks;
    }

    init_cpu(&cpu, &bus);
    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i) {
        write_u16(&bus, MEMBER_RECORD + MEMBER_MODIFIERS + 2u * i, 0xffffu);
        write_u16(&bus, ITEM_RECORD + ITEM_MODIFIERS + 2u * i, 1u);
    }
    result = Lufia2PartyAccumulateEquipmentModifiers(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("wrap flow", 0u, result.flow, LUFIA2_EXECUTION_RETURNED);
    ++checks;
    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i) {
        const uint16_t got = read_u16(
            &bus, MEMBER_RECORD + MEMBER_MODIFIERS + 2u * i);
        if (got != 0u)
            return fail("independent carry/wrap", i, got, 0u);
        ++checks;
    }

    init_cpu(&cpu, &bus);
    cpu.accumulator_is_8_bit = 1u;
    write_u16(&bus, MEMBER_RECORD + MEMBER_MODIFIERS, 0x1234u);
    result = Lufia2PartyAccumulateEquipmentModifiers(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != 0x82f722u)
        return fail("width handoff", 0u, result.pc, 0x82f722u);
    if (read_u16(&bus, MEMBER_RECORD + MEMBER_MODIFIERS) != 0x1234u)
        return fail("handoff did not write", 0u,
            read_u16(&bus, MEMBER_RECORD + MEMBER_MODIFIERS), 0x1234u);
    checks += 2u;

    printf("party equipment modifier test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
