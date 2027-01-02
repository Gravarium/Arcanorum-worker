#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/party.h"

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    MEMBER_COUNT = WRAM + 0x0a7au,
    MEMBER_IDS = WRAM + 0x0a7bu,
    MEMBER_POINTERS = WRAM + 0x0a80u,
    RECORD_TABLE = 0x859ebau,
    PARTY_CAPACITY = 4u
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[Canonical(address)] |
        ((uint16_t)bus->bytes[Canonical(address + 1u)] << 8));
}

typedef struct OperationResult {
    Lufia2ExecutionResult result;
    Lufia2CpuState cpu;
} OperationResult;

static OperationResult Add(const Lufia2Memory *memory, uint8_t id) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.accumulator = id;
    OperationResult operation = {Lufia2PartyAddMenuMember(memory, &cpu), cpu};
    return operation;
}

static OperationResult Remove(const Lufia2Memory *memory, uint8_t id) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.accumulator = id;
    OperationResult operation = {Lufia2PartyRemoveMenuMember(memory, &cpu), cpu};
    return operation;
}

static int Check(int ok, const char *label) {
    if (ok) return 0;
    fprintf(stderr, "FAIL %s\n", label);
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    int failures = 0;

    for (unsigned slot = 0u; slot < PARTY_CAPACITY; ++slot)
        Write(&bus, MEMBER_IDS + slot, 0xffu);
    const uint16_t record_offsets[PARTY_CAPACITY] = {0x1000u, 0x1100u, 0x1200u, 0x1300u};
    for (unsigned id = 1u; id <= PARTY_CAPACITY; ++id)
        Write16(&bus, RECORD_TABLE + 2u * id, record_offsets[id - 1u]);

    for (unsigned id = 1u; id <= PARTY_CAPACITY; ++id) {
        const OperationResult operation = Add(&memory, (uint8_t)id);
        failures |= Check(operation.result.flow == LUFIA2_EXECUTION_RETURNED &&
                          operation.result.pc == 0x81f74eu, "member add returns success");
        failures |= Check(Read(&bus, MEMBER_COUNT) == id, "active count increments");
        failures |= Check(Read(&bus, MEMBER_IDS + id - 1u) == id, "member ID stored in order");
        failures |= Check(Read16(&bus, MEMBER_POINTERS + 2u * (id - 1u)) ==
                          record_offsets[id - 1u], "record pointer rebuilt");
        checks += 4u;
    }
    failures |= Check(Read(&bus, MEMBER_IDS + PARTY_CAPACITY - 1u) == PARTY_CAPACITY,
                      "fourth member fills last slot");
    checks++;

    const uint8_t before_count = Read(&bus, MEMBER_COUNT);
    const OperationResult duplicate = Add(&memory, 2u);
    failures |= Check(duplicate.result.flow == LUFIA2_EXECUTION_RETURNED &&
                      duplicate.result.pc == 0x81f741u && duplicate.cpu.carry &&
                      duplicate.cpu.accumulator == 2u, "duplicate rejected with source result 2");
    failures |= Check(Read(&bus, MEMBER_COUNT) == before_count, "duplicate leaves count unchanged");
    checks += 2u;

    const OperationResult full = Add(&memory, 5u);
    failures |= Check(full.result.flow == LUFIA2_EXECUTION_RETURNED &&
                      full.result.pc == 0x81f73bu && full.cpu.carry && full.cpu.accumulator == 1u,
                      "fifth member rejected with source result 1");
    failures |= Check(Read(&bus, MEMBER_COUNT) == PARTY_CAPACITY &&
                      Read(&bus, MEMBER_IDS + 3u) == 4u, "full rejection preserves four members");
    checks += 2u;

    const OperationResult removed = Remove(&memory, 2u);
    failures |= Check(removed.result.flow == LUFIA2_EXECUTION_RETURNED &&
                      removed.result.pc == 0x81f788u, "middle removal returns success");
    failures |= Check(Read(&bus, MEMBER_COUNT) == 3u, "middle removal decrements count");
    failures |= Check(Read(&bus, MEMBER_IDS) == 1u && Read(&bus, MEMBER_IDS + 1u) == 3u &&
                      Read(&bus, MEMBER_IDS + 2u) == 4u && Read(&bus, MEMBER_IDS + 3u) == 0xffu,
                      "middle removal compacts and terminates list");
    failures |= Check(Read16(&bus, MEMBER_POINTERS) == 0x1000u &&
                      Read16(&bus, MEMBER_POINTERS + 2u) == 0x1200u &&
                      Read16(&bus, MEMBER_POINTERS + 4u) == 0x1300u &&
                      Read16(&bus, MEMBER_POINTERS + 6u) == 0u,
                      "middle removal rebuilds four pointers");
    checks += 4u;

    /* Remove down to one, then verify the source's final-member guard. */
    (void)Remove(&memory, 3u);
    (void)Remove(&memory, 4u);
    const uint8_t last_count = Read(&bus, MEMBER_COUNT);
    const uint8_t last_id = Read(&bus, MEMBER_IDS);
    const uint16_t last_pointer = Read16(&bus, MEMBER_POINTERS);
    const OperationResult last = Remove(&memory, last_id);
    failures |= Check(last.result.flow == LUFIA2_EXECUTION_RETURNED &&
                      last.result.pc == 0x81f76eu && last.cpu.carry && last.cpu.accumulator == 1u,
                      "last member removal returns empty-list result");
    failures |= Check(Read(&bus, MEMBER_COUNT) == last_count &&
                      Read(&bus, MEMBER_IDS) == last_id &&
                      Read16(&bus, MEMBER_POINTERS) == last_pointer,
                      "last-member rejection leaves list unchanged");
    checks += 2u;

    /* The source tests an existing ID's sign bit before equality. */
    for (unsigned id = 0u; id < 0x80u; ++id) {
        for (unsigned slot = 0u; slot < PARTY_CAPACITY; ++slot)
            Write(&bus, MEMBER_IDS + slot, 0xffu);
        Write(&bus, MEMBER_IDS, (uint8_t)id);
        Write(&bus, MEMBER_COUNT, 1u);
        for (unsigned slot = 0u; slot < PARTY_CAPACITY; ++slot)
            Write16(&bus, MEMBER_POINTERS + 2u * slot,
                    (uint16_t)(0x5100u + slot));

        const OperationResult repeated = Add(&memory, (uint8_t)id);
        failures |= Check(repeated.result.flow == LUFIA2_EXECUTION_RETURNED &&
                          repeated.result.pc == 0x81f741u && repeated.cpu.carry &&
                          (uint8_t)repeated.cpu.accumulator == 2u,
                          "all nonnegative byte IDs take duplicate return");
        failures |= Check(Read(&bus, MEMBER_COUNT) == 1u &&
                          Read(&bus, MEMBER_IDS) == id &&
                          Read(&bus, MEMBER_IDS + 1u) == 0xffu,
                          "duplicate sweep preserves party ID list and count");
        int pointers_unchanged = 1;
        for (unsigned slot = 0u; slot < PARTY_CAPACITY; ++slot)
            pointers_unchanged &= Read16(&bus, MEMBER_POINTERS + 2u * slot) ==
                                  (uint16_t)(0x5100u + slot);
        failures |= Check(pointers_unchanged,
                          "duplicate sweep does not rebuild member pointers");
        checks += 3u;
    }

    free(bus.bytes);
    if (failures) return 1;
    printf("party menu membership capacity checks: %u passed\n", checks);
    return 0;
}
