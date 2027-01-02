#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "lufia2/party.h"
#include "lufia2/menu_equipment_commands.h"

enum {
    ADDRESS_MASK = 0x00ffffffu,
    WRAM = 0x7e0000u,
    MEMBER_RECORD = WRAM + 0x1000u,
    ITEM_RECORD = WRAM + 0x0b77u,
    ITEM_ID_ADDRESS = WRAM + 0x0a06u,
    DP_EQUIPMENT_MEMBER = 0x2au,
    EQUIPMENT_SLOTS = 0x66u,
    MEMBER_MODIFIERS = 0x86u,
    ITEM_MODIFIERS = 0x1eu,
    MODIFIER_COUNT = 7u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct RebuildFixture {
    TestBus *bus;
    const Lufia2Memory *memory;
    uint16_t item_modifiers[512][MODIFIER_COUNT];
    uint16_t loaded_ids[6];
    unsigned loaded_count;
} RebuildFixture;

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

static uint8_t rebuild_child(void *context, Lufia2CpuState *cpu,
                             uint32_t target, uint32_t site, uint8_t frame) {
    RebuildFixture *fixture = context;
    Lufia2ExecutionResult result;
    cpu->program_bank = (uint8_t)(target >> 16);
    switch (target) {
    case 0x82f6a4u:
        result = Lufia2PartyClearSecondaryModifiers(fixture->memory, cpu);
        break;
    case 0x82f703u:
        result = Lufia2PartySelectEquipmentSlot(fixture->memory, cpu);
        break;
    case 0x82f710u:
        result = Lufia2PartyLoadEquipmentItem(
            fixture->memory, cpu, rebuild_child, fixture);
        break;
    case 0x82f722u:
        result = Lufia2PartyAccumulateEquipmentModifiers(fixture->memory, cpu);
        break;
    case 0x81f1c5u: {
        const uint16_t id = (uint16_t)(read_u16(fixture->bus, ITEM_ID_ADDRESS) & 0x01ffu);
        if (fixture->loaded_count >= 6u || frame != 3u)
            return 0u;
        fixture->loaded_ids[fixture->loaded_count++] = id;
        for (unsigned i = 0u; i < MODIFIER_COUNT; ++i)
            write_u16(fixture->bus, ITEM_RECORD + ITEM_MODIFIERS + 2u * i,
                      fixture->item_modifiers[id][i]);
        result = (Lufia2ExecutionResult){LUFIA2_EXECUTION_RETURNED, 0x81f1c8u, 0u};
        break;
    }
    default:
        return 0u;
    }
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return 0u;
    cpu->stack = (uint16_t)(cpu->stack + frame);
    cpu->program_bank = (uint8_t)(site >> 16);
    return 1u;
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

    init_cpu(&cpu, &bus);
    RebuildFixture rebuild = {.bus = &bus, .memory = &memory};
    const uint16_t equipped_ids[6] = {5u, 0u, 9u, 5u, 0x0207u, 0u};
    for (unsigned slot = 0u; slot < 6u; ++slot)
        write_u16(&bus, MEMBER_RECORD + EQUIPMENT_SLOTS + 2u * slot,
                  equipped_ids[slot]);
    for (unsigned id = 0u; id < 512u; ++id)
        for (unsigned i = 0u; i < MODIFIER_COUNT; ++i)
            rebuild.item_modifiers[id][i] = (uint16_t)(id + 3u * i);
    result = Lufia2PartyRebuildEquipmentModifiers(
        &memory, &cpu, rebuild_child, &rebuild);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f863u)
        return fail("six-slot rebuild flow", 0u, result.pc, 0x82f863u);
    ++checks;
    if (rebuild.loaded_count != 4u)
        return fail("nonempty item loads", 0u, rebuild.loaded_count, 4u);
    ++checks;
    const uint16_t expected_ids[4] = {5u, 9u, 5u, 7u};
    for (unsigned i = 0u; i < 4u; ++i) {
        if (rebuild.loaded_ids[i] != expected_ids[i])
            return fail("slot order or item mask", i,
                rebuild.loaded_ids[i], expected_ids[i]);
        ++checks;
    }
    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i) {
        const uint16_t expected_sum = (uint16_t)(2u * (5u + 3u * i) +
            (9u + 3u * i) + (7u + 3u * i));
        const uint16_t got = read_u16(
            &bus, MEMBER_RECORD + MEMBER_MODIFIERS + 2u * i);
        if (got != expected_sum)
            return fail("six-slot modifier sum", i, got, expected_sum);
        ++checks;
    }
    if (cpu.stack != 0x1ff0u || cpu.program_bank != 0x82u)
        return fail("rebuild CPU return", 0u, cpu.stack, 0x1ff0u);
    checks += 2u;

    init_cpu(&cpu, &bus);
    const uint16_t equipped[MODIFIER_COUNT] = {
        0x5100u, 0x6200u, 0x7300u, 0x8400u, 0x9500u, 0xa600u, 0xb700u
    };
    const uint16_t candidate[MODIFIER_COUNT] = {
        0x0011u, 0x0022u, 0x0033u, 0x0044u, 0x0055u, 0x0066u, 0x0077u
    };
    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i) {
        write_u16(&bus, MEMBER_RECORD + MEMBER_MODIFIERS + 2u * i, equipped[i]);
        write_u16(&bus, ITEM_RECORD + ITEM_MODIFIERS + 2u * i, candidate[i]);
    }
    result = Lufia2PartyPrepareEquipmentComparison(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f7b3u)
        return fail("prepare comparison flow", 0u, result.pc, 0x82f7b3u);
    ++checks;
    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i) {
        const uint16_t preview = read_u16(
            &bus, MEMBER_RECORD + 0x37u + 2u * i);
        const uint16_t original = read_u16(
            &bus, MEMBER_RECORD + MEMBER_MODIFIERS + 2u * i);
        const uint16_t expected_preview = (uint16_t)(equipped[i] + candidate[i]);
        if (preview != expected_preview)
            return fail("prepared preview sum", i, preview, expected_preview);
        if (original != equipped[i])
            return fail("preview changed equipped accumulator", i,
                original, equipped[i]);
        checks += 2u;
    }

    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i)
        write_u16(&bus, MEMBER_RECORD + 0x37u + 2u * i,
                  (uint16_t)(0xffe0u + 3u * i));
    result = Lufia2PartyAddEquipmentComparison(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f7fcu)
        return fail("add comparison flow", 0u, result.pc, 0x82f7fcu);
    ++checks;
    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i) {
        const uint16_t got = read_u16(&bus, MEMBER_RECORD + 0x37u + 2u * i);
        const uint16_t expected_sum = (uint16_t)(0xffe0u + 3u * i + candidate[i]);
        if (got != expected_sum)
            return fail("comparison add/wrap", i, got, expected_sum);
        ++checks;
    }

    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i)
        write_u16(&bus, MEMBER_RECORD + 0x37u + 2u * i,
                  (uint16_t)(candidate[i] + 0x20u + i));
    result = Lufia2PartySubtractEquipmentComparison(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f845u)
        return fail("subtract comparison flow", 0u, result.pc, 0x82f845u);
    ++checks;
    for (unsigned i = 0u; i < MODIFIER_COUNT; ++i) {
        const uint16_t got = read_u16(&bus, MEMBER_RECORD + 0x37u + 2u * i);
        const uint16_t expected_difference = (uint16_t)(0x20u + i);
        if (got != expected_difference)
            return fail("comparison subtract", i, got, expected_difference);
        ++checks;
    }

    cpu.program_bank = 0x82u;
    cpu.accumulator_is_8_bit = 0u;
    cpu.index_is_8_bit = 0u;
    cpu.decimal = 0u;
    for (unsigned i = 0u; i < 65536u; ++i) {
        const uint16_t primary_base = (uint16_t)i;
        const uint16_t secondary_base = (uint16_t)(i * 257u + 0x55aau);
        const uint16_t primary_bonus = (uint16_t)(i * 977u + 0x1234u);
        const uint16_t secondary_bonus = (uint16_t)(0xffffu - i);
        write_u16(&bus, ITEM_RECORD + 0x1eu, primary_base);
        write_u16(&bus, ITEM_RECORD + 0x20u, secondary_base);
        write_u16(&bus, ITEM_RECORD + 0x22u, primary_bonus);
        write_u16(&bus, ITEM_RECORD + 0x24u, secondary_bonus);
        result = Lufia2MenuWeightEquipmentStats(&memory, &cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82bb90u)
            return fail("strongest score flow", i, result.pc, 0x82bb90u);
        ++checks;
        const uint16_t primary_score = read_u16(&bus, ITEM_RECORD + 0x1eu);
        const uint16_t secondary_score = read_u16(&bus, ITEM_RECORD + 0x20u);
        const uint16_t expected_primary = (uint16_t)(primary_base + primary_bonus);
        const uint16_t expected_secondary = (uint16_t)(secondary_base +
            (secondary_bonus >> 2u) + (primary_bonus >> 2u));
        if (primary_score != expected_primary)
            return fail("strongest primary score", i, primary_score, expected_primary);
        if (secondary_score != expected_secondary)
            return fail("strongest secondary score", i, secondary_score, expected_secondary);
        checks += 2u;
    }

    printf("party equipment modifier test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
