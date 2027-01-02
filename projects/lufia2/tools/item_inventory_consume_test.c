#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "lufia2/item.h"

enum {
    INVENTORY_BASE = 0x0a8du,
    ITEM_ID = 0x0a06u,
    SELECTED_SLOT = 0x0a08u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct ChildContext { const Lufia2Memory *memory; } ChildContext;

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint16_t packed(unsigned item, unsigned quantity) {
    return (uint16_t)((item & 0x01ffu) | ((quantity & 0x7fu) << 9));
}

static uint16_t read_slot(const TestBus *bus, unsigned slot) {
    const unsigned address = INVENTORY_BASE + 2u * slot;
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}

static void write_slot(TestBus *bus, unsigned slot, uint16_t value) {
    const unsigned address = INVENTORY_BASE + 2u * slot;
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static uint8_t dispatch_item_child(void *context, Lufia2CpuState *cpu,
    uint32_t target, uint32_t site, uint8_t frame_size) {
    (void)site;
    (void)frame_size;
    ChildContext *child = context;
    Lufia2ExecutionResult result;
    switch (target) {
    case 0x81f15bu:
        result = Lufia2InventoryConsumeRequestedItem(
            child->memory, cpu, dispatch_item_child, context);
        break;
    case 0x81f114u:
        result = Lufia2InventoryRemoveQuantity(child->memory, cpu);
        break;
    default:
        return 0u;
    }
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return 0u;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return 1u;
}

static int fail(const char *label, unsigned got, unsigned expected) {
    fprintf(stderr, "%s got=%u expected=%u\n", label, got, expected);
    return 1;
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    ChildContext child = {&memory};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    unsigned checks = 0u;

    const unsigned item = 0x0123u;
    write_slot(&bus, 4u, packed(item, 1u));
    write_slot(&bus, 95u, packed(item, 3u));
    write_slot(&bus, 2u, packed(item, 4u));
    bus.bytes[ITEM_ID] = (uint8_t)item;
    bus.bytes[ITEM_ID + 1u] = (uint8_t)(item >> 8);
    const uint16_t original_stack = cpu.stack;
    Lufia2ExecutionResult first = Lufia2InventoryConsumeMenuItem(
        &memory, &cpu, dispatch_item_child, &child);
    if (first.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("menu consume flow", first.flow, LUFIA2_EXECUTION_RETURNED);
    if (read_slot(&bus, 95u) != packed(item, 2u))
        return fail("highest matching slot partial consume", read_slot(&bus, 95u), packed(item, 2u));
    if (read_slot(&bus, 4u) != packed(item, 1u) || read_slot(&bus, 2u) != packed(item, 4u))
        return fail("other duplicate stacks unchanged", read_slot(&bus, 4u), packed(item, 1u));
    if (bus.bytes[SELECTED_SLOT] != 95u)
        return fail("reverse scan selected slot", bus.bytes[SELECTED_SLOT], 95u);
    if (cpu.stack != original_stack)
        return fail("menu consume stack restore", cpu.stack, original_stack);
    checks += 5u;

    Lufia2ExecutionResult second = Lufia2InventoryConsumeMenuItem(
        &memory, &cpu, dispatch_item_child, &child);
    if (second.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("second consume flow", second.flow, LUFIA2_EXECUTION_RETURNED);
    if (read_slot(&bus, 95u) != packed(item, 1u))
        return fail("second consume leaves one unit", read_slot(&bus, 95u), packed(item, 1u));
    if (read_slot(&bus, 4u) != packed(item, 1u))
        return fail("next duplicate stack untouched", read_slot(&bus, 4u), packed(item, 1u));
    checks += 3u;

    Lufia2ExecutionResult third = Lufia2InventoryConsumeMenuItem(
        &memory, &cpu, dispatch_item_child, &child);
    if (third.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("third consume flow", third.flow, LUFIA2_EXECUTION_RETURNED);
    if (read_slot(&bus, 95u) != 0u)
        return fail("last unit clears stack", read_slot(&bus, 95u), 0u);
    if (read_slot(&bus, 4u) != packed(item, 1u))
        return fail("duplicate stack remains next", read_slot(&bus, 4u), packed(item, 1u));
    checks += 3u;

    bus.bytes[ITEM_ID] = 0x55u;
    bus.bytes[ITEM_ID + 1u] = 0x01u;
    Lufia2ExecutionResult missing = Lufia2InventoryConsumeMenuItem(
        &memory, &cpu, dispatch_item_child, &child);
    if (missing.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("missing item flow", missing.flow, LUFIA2_EXECUTION_RETURNED);
    if (read_slot(&bus, 4u) != packed(item, 1u) || read_slot(&bus, 2u) != packed(item, 4u))
        return fail("missing item leaves inventory", read_slot(&bus, 4u), packed(item, 1u));
    checks += 2u;

    write_slot(&bus, 12u, packed(0x0155u, 5u));
    bus.bytes[SELECTED_SLOT] = 12u;
    cpu.accumulator = 2u;
    Lufia2ExecutionResult bulk_partial = Lufia2InventoryRemoveQuantity(&memory, &cpu);
    if (bulk_partial.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("bulk partial flow", bulk_partial.flow, LUFIA2_EXECUTION_RETURNED);
    if (read_slot(&bus, 12u) != packed(0x0155u, 3u))
        return fail("bulk partial quantity", read_slot(&bus, 12u), packed(0x0155u, 3u));
    checks += 2u;

    cpu.accumulator = 3u;
    Lufia2ExecutionResult bulk_clear = Lufia2InventoryRemoveQuantity(&memory, &cpu);
    if (bulk_clear.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("bulk clear flow", bulk_clear.flow, LUFIA2_EXECUTION_RETURNED);
    if (read_slot(&bus, 12u) != 0u)
        return fail("bulk exact quantity clears slot", read_slot(&bus, 12u), 0u);
    checks += 2u;

    write_slot(&bus, 14u, packed(0x0155u, 5u));
    bus.bytes[SELECTED_SLOT] = 14u;
    cpu.accumulator = 6u;
    Lufia2ExecutionResult bulk_over_remove =
        Lufia2InventoryRemoveQuantity(&memory, &cpu);
    if (bulk_over_remove.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("bulk over-remove flow", bulk_over_remove.flow,
                    LUFIA2_EXECUTION_RETURNED);
    if (read_slot(&bus, 14u) != 0u)
        return fail("bulk over-remove clears slot", read_slot(&bus, 14u), 0u);
    if ((cpu.accumulator & 0xffu) != 5u)
        return fail("bulk over-remove returns available quantity",
                    cpu.accumulator & 0xffu, 5u);
    checks += 3u;

    printf("item inventory consume test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
