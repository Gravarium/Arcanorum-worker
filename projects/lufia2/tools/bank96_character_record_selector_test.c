#include "lufia2/party.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    CHARACTER_TABLE = 0x9685c0u,
    CHARACTER_SOURCE = 0x96a5c0u,
    DESTINATION = 0x7e2000u,
    CHARACTER_ID = 0x37u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;
static uint32_t CanonicalAddress(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (bank >= 0x80u && bank <= 0xbfu && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}
static uint8_t Read(void *context, uint32_t address) {
    return ((TestBus *)context)->bytes[CanonicalAddress(address)];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((TestBus *)context)->bytes[CanonicalAddress(address)] = value;
}
static void Write16(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}
static uint16_t Read16(const TestBus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}
static int fail(const char *label, unsigned got, unsigned expected) {
    fprintf(stderr, "%s got=$%04X expected=$%04X\n", label, got, expected);
    return 1;
}

int main(void) {
    TestBus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    const uint16_t relative_record = 0x2000u;
    const uint32_t source = 0x9685c0u + relative_record;
    const uint8_t source_id = CHARACTER_ID;
    const uint16_t initial_stack = 0x1ff0u;
    const uint8_t initial_db = 0x7eu;
    unsigned checks = 0u;

    Write16(&bus, CHARACTER_TABLE + 2u * CHARACTER_ID, relative_record);
    for (unsigned offset = 0u; offset < 0xc0u; ++offset)
        bus.bytes[DESTINATION + offset] = 0xccu;
    for (unsigned offset = 0u; offset < 0x0du; ++offset)
        bus.bytes[source + offset] = (uint8_t)(0x40u + offset);
    bus.bytes[source + 0x0eu] = 0x5au;
    Write16(&bus, source + 0x11u, 0x1234u);
    Write16(&bus, source + 0x13u, 0x5678u);
    Write16(&bus, source + 0x15u, 0x9abcu);
    Write16(&bus, source + 0x17u, 0xdef0u);
    for (unsigned i = 0u; i < 4u; ++i)
        bus.bytes[source + 0x19u + i] = (uint8_t)(i + 1u);

    uint32_t cursor = source + 0x21u;
    bus.bytes[cursor++] = 5u;       /* below six: consume, do not store */
    Write16(&bus, cursor, 0xbeefu); cursor += 2u;
    bus.bytes[cursor++] = 6u;       /* destination $48 */
    Write16(&bus, cursor, 0x1122u); cursor += 2u;
    bus.bytes[cursor++] = 134u;     /* ASL carry survives REP into ADC */
    Write16(&bus, cursor, 0xbcdeu); cursor += 2u;
    bus.bytes[cursor++] = 7u;       /* enemy script offset: destination $4A */
    Write16(&bus, cursor, 0x3456u); cursor += 2u;
    bus.bytes[cursor++] = 8u;       /* destination $4C */
    Write16(&bus, cursor, 0x789au); cursor += 2u;
    bus.bytes[cursor++] = 21u;      /* computed destination $66 */
    Write16(&bus, cursor, 0x2468u); cursor += 2u;
    bus.bytes[cursor++] = 43u;      /* computed destination $92 */
    Write16(&bus, cursor, 0xace0u); cursor += 2u;
    bus.bytes[cursor++] = 133u;     /* 8-bit result $7F << 1 => $FE */
    Write16(&bus, cursor, 0xabcdu); cursor += 2u;
    bus.bytes[cursor++] = 255u;     /* wrapped ASL result plus carry => $013B */
    Write16(&bus, cursor, 0xcdefu); cursor += 2u;
    bus.bytes[cursor] = 0u;

    cpu.program_bank = 0x81u;
    cpu.data_bank = initial_db;
    cpu.accumulator = source_id;
    cpu.stack = initial_stack;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    /* $96:09F2 aliases low WRAM $7E:09F2 on the SNES bus. */
    bus.bytes[0x7e09f2u] = source_id;
    Write16(&bus, 0x00b2u, (uint16_t)DESTINATION);

    const Lufia2ExecutionResult result = Lufia2PartyNewRecord(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81fce1u) {
        fprintf(stderr, "new record return flow=%u pc=$%06X\n",
                result.flow, result.pc);
        free(bus.bytes);
        return 1;
    }
    ++checks;
    if (Read16(&bus, DESTINATION + 0x48u) != 0xde22u)
        return fail("selector 6 plus selector 134 carry", Read16(&bus, DESTINATION + 0x48u), 0xde22u);
    ++checks;
    if (Read16(&bus, DESTINATION + 0x4au) != 0x3456u)
        return fail("selector 7", Read16(&bus, DESTINATION + 0x4au), 0x3456u);
    ++checks;
    if (Read16(&bus, DESTINATION + 0x4cu) != 0x789au)
        return fail("selector 8", Read16(&bus, DESTINATION + 0x4cu), 0x789au);
    ++checks;
    if (Read16(&bus, DESTINATION + 0x66u) != 0x2468u)
        return fail("selector 21 party-record boundary", Read16(&bus, DESTINATION + 0x66u), 0x2468u);
    ++checks;
    if (Read16(&bus, DESTINATION + 0x92u) != 0xace0u)
        return fail("selector 43 modifier-record boundary", Read16(&bus, DESTINATION + 0x92u), 0xace0u);
    ++checks;
    if (Read16(&bus, DESTINATION + 0x146u) != 0xabcdu)
        return fail("selector 133", Read16(&bus, DESTINATION + 0x146u), 0xabcdu);
    ++checks;
    if (Read16(&bus, DESTINATION + 0x13bu) != 0xcdefu)
        return fail("selector 255 wrap/carry", Read16(&bus, DESTINATION + 0x13bu), 0xcdefu);
    ++checks;
    if (bus.bytes[DESTINATION + 0x50u] != source_id)
        return fail("stored character key", bus.bytes[DESTINATION + 0x50u], source_id);
    ++checks;
    for (unsigned offset = 0u; offset + 1u < 0xc0u; ++offset) {
        if (Read16(&bus, DESTINATION + offset) == 0xbeefu)
            return fail("selector 5 payload not copied", offset, 0x00c0u);
    }
    ++checks;
    ++checks;
    for (unsigned i = 0u; i < 0x0du; ++i) {
        if (bus.bytes[DESTINATION + i] != (uint8_t)(0x40u + i))
            return fail("name copy", bus.bytes[DESTINATION + i], 0x40u + i);
        ++checks;
    }
    if (cpu.stack != initial_stack)
        return fail("stack", cpu.stack, initial_stack);
    ++checks;
    if (cpu.data_bank != initial_db)
        return fail("DBR", cpu.data_bank, initial_db);
    ++checks;

    printf("bank-$96 character selector checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
