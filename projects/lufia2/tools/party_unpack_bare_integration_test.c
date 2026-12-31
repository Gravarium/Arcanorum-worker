#include "lufia2/party.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1u << 24,
    SOURCE = 0x5000u,
    RECORD = 0x3000u,
    RECORD_BANK = 0x7eu,
    MEMBER_WORK = 0x9709fau,
    BASE_TABLE = 0x97b93cu,
    EXPERIENCE_START = 0x97b99eu,
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiplier;
    uint8_t multiplicand;
} Bus;

static uint32_t CanonicalAddress(uint32_t address) {
    address &= 0x00ffffffu;
    if ((address >> 16u) == 0x97u && (address & 0xffffu) < 0x2000u)
        return 0x7e0000u | (address & 0x1fffu);
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address = CanonicalAddress(address);
    if (address == 0x004216u || address == 0x004217u) {
        const uint16_t product = (uint16_t)bus->multiplier * bus->multiplicand;
        return address == 0x004216u ? (uint8_t)product : (uint8_t)(product >> 8u);
    }
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address = CanonicalAddress(address);
    if (address == 0x004202u) bus->multiplier = value;
    if (address == 0x004203u) bus->multiplicand = value;
    bus->bytes[address] = value;
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
                      ((uint16_t)Read(bus, address + 1u) << 8u));
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint32_t source = 0x7e0000u | SOURCE;
    const uint32_t record = 0x7e0000u | RECORD;

    /* Bare member record: level, prefix, one name byte + FF, two trailer
       words, nine bonus words, then the source byte copied to record $BC. */
    bus.bytes[source + 0u] = 1u;
    bus.bytes[source + 1u] = 0u;
    bus.bytes[source + 2u] = 0x34u;
    bus.bytes[source + 3u] = 0x12u;
    bus.bytes[source + 4u] = 0x21u;
    bus.bytes[source + 5u] = 0xffu;
    bus.bytes[source + 6u] = 0x78u;
    bus.bytes[source + 7u] = 0x56u;
    bus.bytes[source + 8u] = 0xbcu;
    bus.bytes[source + 9u] = 0x9au;
    for (unsigned i = 0u; i < 9u; ++i) {
        bus.bytes[source + 9u + 2u * i] = (uint8_t)(0x10u + i);
        bus.bytes[source + 10u + 2u * i] = 0u;
    }
    bus.bytes[source + 27u] = 0x5au;

    /* Flat synthetic table: zero growth, distinct initial values, level-1
       fixed-point step. These bytes test composition, not authored data. */
    bus.bytes[MEMBER_WORK] = 0u;
    for (unsigned i = 0u; i < 7u; ++i)
        bus.bytes[BASE_TABLE + 2u * i] = (uint8_t)(20u + i);
    bus.bytes[EXPERIENCE_START] = 0x14u;
    bus.bytes[EXPERIENCE_START + 1u] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = RECORD_BANK;
    cpu.direct_page = 0u;
    cpu.stack = 0x1ff0u;
    cpu.x = SOURCE;
    cpu.y = RECORD;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    const Lufia2ExecutionResult result =
        Lufia2PartyUnpackMemberBare(&memory, &cpu);
    unsigned checks = 0u;
#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #expr); \
    free(bus.bytes); return 1; } ++checks; } while (0)
    CHECK(result.flow == LUFIA2_EXECUTION_RETURNED);
    CHECK(result.pc == 0x81ef92u);
    CHECK(Read16(&bus, record + 0x0eu) == 1u);
    CHECK(Read16(&bus, record + 0x94u) == 0x1234u);
    CHECK(Read(&bus, record + 0x96u) == 0x21u);
    CHECK(Read(&bus, record + 0x97u) == 0xffu);
    CHECK(Read16(&bus, record + 0x5fu) == 0x5678u);
    /* The shared tail replaces record $62-$64 with the 24-bit threshold,
       so the second trailer word's high byte is replaced by threshold low. */
    CHECK(Read16(&bus, record + 0x61u) == 0x0abcu);
    for (unsigned i = 0u; i < 7u; ++i) {
        CHECK(Read16(&bus, record + 0x66u + 2u * i) == 0u);
        CHECK(Read16(&bus, record + 0x51u + 2u * i) == (uint16_t)(20u + i));
        CHECK(Read16(&bus, record + 0x74u + 2u * i) == (uint16_t)(0x10u + i));
    }
    CHECK(Read(&bus, record + 0xbcu) == 0x5au);
    CHECK(Read16(&bus, record + 0x25u) == 36u);
    CHECK(Read16(&bus, record + 0x27u) == 38u);
    CHECK(Read16(&bus, record + 0x11u) == Read16(&bus, record + 0x25u));
    CHECK(Read16(&bus, record + 0x13u) == Read16(&bus, record + 0x27u));
    CHECK(Read(&bus, 0x7e0a2au) == 10u);
    CHECK(Read(&bus, 0x7e0a2bu) == 0u);
    CHECK(Read(&bus, 0x7e0a2cu) == 0u);
    CHECK(cpu.data_bank == RECORD_BANK);
    CHECK(cpu.stack == 0x1ff0u);
    CHECK(cpu.y == 0x0013u);
    printf("party bare unpack integration: %u checks passed (synthetic record/table, real unpack/base/experience/derived source path)\n", checks);
    free(bus.bytes);
    return 0;
}
