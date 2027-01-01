#include "lufia2/item.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    INVENTORY_BASE = 0x0a8du,
    INVENTORY_BYTES = 0x00c0u,
    ITEM_ID = 0x0a06u,
    REMAINDER = 0x09f4u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint8_t ReadByte(void *context, uint32_t address) {
    return ((TestBus *)context)->bytes[address & 0x00ffffffu];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    ((TestBus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint16_t Packed(unsigned id, unsigned count) {
    return (uint16_t)((id & 0x01ffu) | ((count & 0x7fu) << 9u));
}

static uint16_t ReadWord(const TestBus *bus, unsigned address) {
    return (uint16_t)(bus->bytes[address] |
                      ((uint16_t)bus->bytes[address + 1u] << 8u));
}

static void WriteWord(TestBus *bus, unsigned address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8u);
}

static int Check(int condition, const char *label, unsigned got, unsigned expected) {
    if (condition) return 1;
    fprintf(stderr, "FAIL %s got=%u expected=%u\n", label, got, expected);
    return 0;
}

static Lufia2ExecutionResult Add(TestBus *bus, const Lufia2Memory *memory,
                                 unsigned id, unsigned amount) {
    memset(bus->bytes + INVENTORY_BASE, 0, INVENTORY_BYTES);
    WriteWord(bus, ITEM_ID, Packed(id, amount));
    bus->bytes[REMAINDER] = (uint8_t)amount;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2InventoryAdd(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED) return result;
    return result;
}

int main(void) {
    TestBus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    unsigned checks = 0u;

    Lufia2ExecutionResult result = Add(&bus, &memory, 0x01ffu, 99u);
    checks += (unsigned)Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                              result.pc == 0x81f0d8u,
                              "empty insertion returns at F0D8", result.pc, 0x81f0d8u);
    checks += (unsigned)Check(ReadWord(&bus, INVENTORY_BASE) == Packed(0x01ffu, 99u),
                              "empty insertion stores maximum legal 9-bit ID and 99 count",
                              ReadWord(&bus, INVENTORY_BASE), Packed(0x01ffu, 99u));
    checks += (unsigned)Check(ReadWord(&bus, ITEM_ID) == 0u,
                              "empty insertion consumes pending packed item",
                              ReadWord(&bus, ITEM_ID), 0u);

    result = Add(&bus, &memory, 0x0123u, 100u);
    checks += (unsigned)Check(ReadWord(&bus, INVENTORY_BASE) == Packed(0x0123u, 100u),
                              "empty insertion copies incoming 7-bit quantity without a 99 clamp",
                              ReadWord(&bus, INVENTORY_BASE), Packed(0x0123u, 100u));

    memset(bus.bytes + INVENTORY_BASE, 0, INVENTORY_BYTES);
    WriteWord(&bus, INVENTORY_BASE, Packed(0x0123u, 98u));
    WriteWord(&bus, ITEM_ID, Packed(0x0123u, 3u));
    bus.bytes[REMAINDER] = 3u;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    result = Lufia2InventoryAdd(&memory, &cpu);
    checks += (unsigned)Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                              result.pc == 0x81f113u,
                              "merge returns at F113", result.pc, 0x81f113u);
    checks += (unsigned)Check(ReadWord(&bus, INVENTORY_BASE) == Packed(0x0123u, 99u),
                              "merge clamps existing stack at 99",
                              ReadWord(&bus, INVENTORY_BASE), Packed(0x0123u, 99u));
    checks += (unsigned)Check(bus.bytes[REMAINDER] == 4u,
                              "merge doubles the two-unit remainder in scratch", bus.bytes[REMAINDER], 4u);
    checks += (unsigned)Check(ReadWord(&bus, ITEM_ID) == Packed(0x0123u, 2u),
                              "merge repacks two excess units into pending item",
                              ReadWord(&bus, ITEM_ID), Packed(0x0123u, 2u));

    memset(bus.bytes + INVENTORY_BASE, 0, INVENTORY_BYTES);
    WriteWord(&bus, INVENTORY_BASE, Packed(0x0123u, 95u));
    WriteWord(&bus, ITEM_ID, Packed(0x0123u, 4u));
    bus.bytes[REMAINDER] = 4u;
    cpu = (Lufia2CpuState){0};
    cpu.program_bank = 0x81u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    result = Lufia2InventoryAdd(&memory, &cpu);
    checks += (unsigned)Check(ReadWord(&bus, INVENTORY_BASE) == Packed(0x0123u, 99u),
                              "exact-limit merge produces 99",
                              ReadWord(&bus, INVENTORY_BASE), Packed(0x0123u, 99u));
    checks += (unsigned)Check(ReadWord(&bus, ITEM_ID) == 0x0100u && bus.bytes[REMAINDER] == 0u,
                              "exact-limit merge leaves only the staged high item-ID bit",
                              ReadWord(&bus, ITEM_ID) | bus.bytes[REMAINDER], 0x0100u);

    memset(bus.bytes + INVENTORY_BASE, 0x55, INVENTORY_BYTES);
    WriteWord(&bus, ITEM_ID, Packed(0x01ffu, 1u));
    cpu = (Lufia2CpuState){0};
    cpu.program_bank = 0x81u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    result = Lufia2InventoryAdd(&memory, &cpu);
    checks += (unsigned)Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                              result.pc == 0x81f0ccu,
                              "full inventory returns at F0CC", result.pc, 0x81f0ccu);
    checks += (unsigned)Check(ReadWord(&bus, ITEM_ID) == Packed(0x01ffu, 1u),
                              "full inventory preserves pending packed item",
                              ReadWord(&bus, ITEM_ID), Packed(0x01ffu, 1u));

    printf("inventory add boundary checks: %u passed (new-slot copy, merge cap/remainder, full-bag path)\n",
           checks);
    free(bus.bytes);
    return checks == 12u ? 0 : 1;
}
