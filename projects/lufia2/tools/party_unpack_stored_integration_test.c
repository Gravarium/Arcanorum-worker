#include "lufia2/party.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1u << 24,
    SOURCE = 0x5000u,
    RECORD = 0x3000u,
    MEMBER_WORK = 0x9709fau,
    BASE_TABLE = 0x97b93cu,
    EXPERIENCE_START = 0x97b99eu,
    EQUIPMENT_MEMBER_DP = 0x002au,
    ITEM_ID = 0x7e0a06u,
    ITEM_BUFFER = 0x7e0b77u,
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiplier;
    uint8_t multiplicand;
} Bus;

static uint32_t Address(uint32_t address) {
    address &= 0x00ffffffu;
    if ((address >> 16u) == 0x97u && (address & 0xffffu) < 0x2000u)
        return 0x7e0000u | (address & 0x1fffu);
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address = Address(address);
    if (address == 0x004216u || address == 0x004217u) {
        const uint16_t product = (uint16_t)bus->multiplier * bus->multiplicand;
        return address == 0x004216u ? (uint8_t)product : (uint8_t)(product >> 8u);
    }
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address = Address(address);
    if (address == 0x004202u) bus->multiplier = value;
    if (address == 0x004203u) bus->multiplicand = value;
    bus->bytes[address] = value;
}

static void Put16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8u);
}

static uint16_t Get16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
                      ((uint16_t)Read(bus, address + 1u) << 8u));
}

typedef struct EquipmentFixture {
    Bus *bus;
    const Lufia2Memory *memory;
    uint16_t loaded_ids[6];
    unsigned loaded_count;
} EquipmentFixture;

static uint8_t EquipmentChild(void *context, Lufia2CpuState *cpu,
                              uint32_t target, uint32_t site, uint8_t frame) {
    EquipmentFixture *fixture = context;
    Lufia2ExecutionResult result;
    cpu->program_bank = (uint8_t)(target >> 16u);
    switch (target) {
    case 0x82f6a4u:
        result = Lufia2PartyClearSecondaryModifiers(fixture->memory, cpu);
        break;
    case 0x82f703u:
        result = Lufia2PartySelectEquipmentSlot(fixture->memory, cpu);
        break;
    case 0x82f710u:
        result = Lufia2PartyLoadEquipmentItem(
            fixture->memory, cpu, EquipmentChild, fixture);
        break;
    case 0x82f722u:
        result = Lufia2PartyAccumulateEquipmentModifiers(fixture->memory, cpu);
        break;
    case 0x81f1c5u: {
        const uint16_t id = Get16(fixture->bus, ITEM_ID);
        if (fixture->loaded_count >= 6u || frame != 3u) return 0u;
        fixture->loaded_ids[fixture->loaded_count++] = id;
        for (unsigned i = 0u; i < 7u; ++i)
            Put16(fixture->bus, ITEM_BUFFER + 0x1eu + 2u * i,
                  (uint16_t)(id + 10u * i));
        result = (Lufia2ExecutionResult){
            LUFIA2_EXECUTION_RETURNED, 0x81f1c8u, 0u};
        break;
    }
    default:
        return 0u;
    }
    if (result.flow != LUFIA2_EXECUTION_RETURNED) return 0u;
    cpu->stack = (uint16_t)(cpu->stack + frame);
    cpu->program_bank = (uint8_t)(site >> 16u);
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint32_t source = 0x7e0000u | SOURCE;
    const uint32_t record = 0x7e0000u | RECORD;

    Put16(&bus, source + 0u, 0x1111u);
    Put16(&bus, source + 2u, 0x2222u);
    Put16(&bus, source + 4u, 0x3333u);
    Put16(&bus, source + 6u, 1u);
    Put16(&bus, source + 8u, 0x1234u);
    bus.bytes[source + 10u] = 0x22u;
    bus.bytes[source + 11u] = 0xffu;
    Put16(&bus, source + 12u, 0x5678u);
    Put16(&bus, source + 14u, 0x9abcu);
    static const uint16_t equipped_ids[6] = {5u, 0u, 9u, 5u, 0x0207u, 0u};
    for (unsigned i = 0u; i < 6u; ++i)
        Put16(&bus, source + 15u + 2u * i, equipped_ids[i]);
    Put16(&bus, source + 27u, 0x7777u); /* seventh copied equipment word */
    Put16(&bus, source + 29u, 0xc35au);

    bus.bytes[MEMBER_WORK] = 0u;
    for (unsigned i = 0u; i < 7u; ++i)
        bus.bytes[BASE_TABLE + 2u * i] = (uint8_t)(20u + i);
    bus.bytes[EXPERIENCE_START] = 0x14u;
    bus.bytes[EXPERIENCE_START + 1u] = 0u;
    Put16(&bus, record + 0x74u, 2u);
    Put16(&bus, record + 0x76u, 3u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.x = SOURCE;
    cpu.y = RECORD;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2PartyUnpackMember(&memory, &cpu);

    unsigned checks = 0u;
#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #expr); \
    free(bus.bytes); return 1; } ++checks; } while (0)
    CHECK(result.flow == LUFIA2_EXECUTION_RETURNED);
    CHECK(result.pc == 0x81ee93u);
    CHECK(Get16(&bus, record + 0u) == 0x1111u);
    CHECK(Get16(&bus, record + 2u) == 0x2222u);
    CHECK(Get16(&bus, record + 4u) == 0x3333u);
    CHECK(Get16(&bus, record + 0x0eu) == 1u);
    CHECK(Get16(&bus, record + 0x94u) == 0x1234u);
    CHECK(Read(&bus, record + 0x96u) == 0x22u);
    CHECK(Read(&bus, record + 0x97u) == 0xffu);
    CHECK(Get16(&bus, record + 0x5fu) == 0x5678u);
    for (unsigned i = 0u; i < 7u; ++i) {
        const uint16_t expected_equipment = i < 6u ? equipped_ids[i] : 0x7777u;
        CHECK(Get16(&bus, record + 0x66u + 2u * i) == expected_equipment);
        CHECK(Get16(&bus, record + 0x51u + 2u * i) == (uint16_t)(20u + i));
    }
    CHECK(Get16(&bus, record + 0xbcu) == 0xc35au);
    CHECK(Get16(&bus, record + 0x74u) == 2u);
    CHECK(Get16(&bus, record + 0x76u) == 3u);
    CHECK(Get16(&bus, record + 0x25u) == 22u);
    CHECK(Get16(&bus, record + 0x27u) == 24u);
    CHECK(Get16(&bus, record + 0x11u) == 22u);
    CHECK(Get16(&bus, record + 0x13u) == 24u);
    CHECK(Read(&bus, 0x7e0a2au) == 10u);
    CHECK(cpu.y == 0x0013u);

    /* Saved item IDs feed the actual six-slot modifier rebuild; the item
       loader is a controlled child that supplies seven synthetic words. */
    Write(&bus, EQUIPMENT_MEMBER_DP, (uint8_t)RECORD);
    Write(&bus, EQUIPMENT_MEMBER_DP + 1u, (uint8_t)(RECORD >> 8u));
    cpu.program_bank = 0x82u;
    cpu.accumulator_is_8_bit = 0u;
    cpu.index_is_8_bit = 0u;
    EquipmentFixture fixture = {.bus = &bus, .memory = &memory};
    const Lufia2ExecutionResult rebuild = Lufia2PartyRebuildEquipmentModifiers(
        &memory, &cpu, EquipmentChild, &fixture);
    CHECK(rebuild.flow == LUFIA2_EXECUTION_RETURNED);
    CHECK(rebuild.pc == 0x82f863u);
    CHECK(fixture.loaded_count == 4u);
    static const uint16_t expected_ids[4] = {5u, 9u, 5u, 7u};
    for (unsigned i = 0u; i < 4u; ++i)
        CHECK(fixture.loaded_ids[i] == expected_ids[i]);
    for (unsigned i = 0u; i < 7u; ++i)
        CHECK(Get16(&bus, record + 0x86u + 2u * i) ==
              (uint16_t)(26u + 40u * i));
    cpu.program_bank = 0x81u;
    cpu.x = RECORD;
    const Lufia2ExecutionResult derived = Lufia2PartyDerivedStats(&memory, &cpu);
    CHECK(derived.flow == LUFIA2_EXECUTION_RETURNED);
    CHECK(Get16(&bus, record + 0x25u) == 22u);
    CHECK(Get16(&bus, record + 0x27u) == 24u);
    CHECK(Get16(&bus, record + 0x29u) == 154u);
    CHECK(Get16(&bus, record + 0x2bu) == 214u);
    CHECK(Get16(&bus, record + 0x2du) == 128u);
    CHECK(Get16(&bus, record + 0x2fu) == 169u);
    CHECK(Get16(&bus, record + 0x31u) == 210u);
    CHECK(Get16(&bus, record + 0x33u) == 199u);
    CHECK(Get16(&bus, record + 0x35u) == 292u);
    CHECK(cpu.data_bank == 0x7eu);
    CHECK(cpu.stack == 0x1ff0u);
    printf("party stored unpack integration: %u checks passed (synthetic stored record, real unpack/base/experience/derived source path)\n", checks);
    free(bus.bytes);
    return 0;
}
