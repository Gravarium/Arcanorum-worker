#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "lufia2/item.h"

enum {
    INVENTORY_BASE = 0x0a8du,
    ITEM_ID = 0x0a06u,
    ITEM_FLAGS = 0x0b84u,
    LIST_SELECTION = 0x14afu,
    COUNTS_BASE = 0x7ff080u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct ChildContext { const Lufia2Memory *memory; uint8_t item_flags; } ChildContext;

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint16_t read_word(const TestBus *bus, unsigned address) {
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}

static void write_word(TestBus *bus, unsigned address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static uint16_t packed(unsigned item, unsigned quantity) {
    return (uint16_t)((item & 0x01ffu) | ((quantity & 0x7fu) << 9));
}

static uint8_t dispatch_child(void *context, Lufia2CpuState *cpu,
                              uint32_t target, uint32_t site, uint8_t frame_size) {
    (void)site;
    ChildContext *child = context;
    Lufia2ExecutionResult result;
    switch (target) {
    case 0x82fbeeu:
        result = Lufia2InventoryReadSelectedItem(child->memory, cpu,
                                                  dispatch_child, context);
        break;
    case 0x81f1c5u:
        child->memory->write_byte(child->memory->context, ITEM_FLAGS, child->item_flags);
        result = (Lufia2ExecutionResult){LUFIA2_EXECUTION_RETURNED, 0x81f1c5u, 0u};
        break;
    case 0x82faf4u:
        result = Lufia2InventorySlotAtQuantityLimit(child->memory, cpu);
        break;
    case 0x82fc97u:
        result = Lufia2ItemIncrementPackedCount(child->memory, cpu);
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

static unsigned item_count(const TestBus *bus, unsigned item) {
    const unsigned byte = COUNTS_BASE + (item >> 1);
    return (bus->bytes[byte] >> ((item & 1u) * 4u)) & 0x0fu;
}

static int run_case(TestBus *bus, const Lufia2Memory *memory, Lufia2CpuState *cpu,
                    ChildContext *child, unsigned item, unsigned slot,
                    unsigned quantity, uint8_t flags, unsigned expected_carry,
                    unsigned expected_count, unsigned expected_slot) {
    write_word(bus, INVENTORY_BASE + 2u * slot, packed(item, quantity));
    write_word(bus, LIST_SELECTION, (uint16_t)(2u * slot));
    bus->bytes[ITEM_ID] = 0u;
    bus->bytes[ITEM_ID + 1u] = 0u;
    bus->bytes[ITEM_FLAGS] = 0u;
    child->item_flags = flags;
    cpu->carry = 0u;
    const uint16_t original_stack = cpu->stack;
    Lufia2ExecutionResult result = Lufia2InventoryDiscardSelectedItem(
        memory, cpu, dispatch_child, child);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("discard flow", result.flow, LUFIA2_EXECUTION_RETURNED);
    if (cpu->carry != expected_carry)
        return fail("discard carry", cpu->carry, expected_carry);
    if (read_word(bus, INVENTORY_BASE + 2u * slot) != expected_slot)
        return fail("discard selected packed slot",
                    read_word(bus, INVENTORY_BASE + 2u * slot), expected_slot);
    if (item_count(bus, item) != expected_count)
        return fail("discard saved per-item count", item_count(bus, item), expected_count);
    if (cpu->stack != original_stack)
        return fail("discard stack restore", cpu->stack, original_stack);
    return 0;
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    ChildContext child = {&memory, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.stack = 0x1ff0u;
    unsigned checks = 0u;

    if (run_case(&bus, &memory, &cpu, &child, 100u, 7u, 4u, 0u,
                 0u, 4u, 0u)) return 1;
    checks += 5u;

    write_word(&bus, INVENTORY_BASE + 2u * 8u, packed(101u, 2u));
    bus.bytes[COUNTS_BASE + (101u >> 1)] = 0x30u;
    if (run_case(&bus, &memory, &cpu, &child, 101u, 8u, 2u, 0x20u,
                 1u, 3u, packed(101u, 2u))) return 1;
    if (read_word(&bus, INVENTORY_BASE + 2u * 8u) != packed(101u, 2u))
        return fail("protected item remains", read_word(&bus, INVENTORY_BASE + 2u * 8u), packed(101u, 2u));
    checks += 6u;

    if (run_case(&bus, &memory, &cpu, &child, 0u, 9u, 0u, 0u,
                 1u, 0u, 0u)) return 1;
    checks += 5u;

    write_word(&bus, INVENTORY_BASE + 2u * 10u, packed(103u, 99u));
    write_word(&bus, LIST_SELECTION, 20u);
    child.item_flags = 0u;
    Lufia2ExecutionResult capped = Lufia2InventoryDiscardSelectedItem(
        &memory, &cpu, dispatch_child, &child);
    if (capped.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("large stack discard flow", capped.flow, LUFIA2_EXECUTION_RETURNED);
    if (read_word(&bus, INVENTORY_BASE + 20u) != 0u)
        return fail("large stack is cleared", read_word(&bus, INVENTORY_BASE + 20u), 0u);
    if (item_count(&bus, 103u) != 15u)
        return fail("large stack count saturates", item_count(&bus, 103u), 15u);
    checks += 3u;

    printf("item inventory discard test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
