#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "core/cpu_internal.h"
#include "core/cpu_ops.h"
#include "lufia2/item.h"
#include "lufia2/menu.h"

enum {
    INVENTORY_BASE = 0x0a8du,
    LIST_SELECTION = 0x14afu,
    COUNTS_BASE = 0x7ff080u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct ChildContext {
    const Lufia2Memory *memory;
    unsigned item_record_loads;
    unsigned reject_messages;
    unsigned other_calls;
} ChildContext;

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

static uint8_t dispatch_child(void *context, Lufia2CpuState *cpu,
                              uint32_t target, uint32_t site, uint8_t frame_size) {
    (void)site;
    ChildContext *child = context;
    if (target == 0x81f194u) {
        child->item_record_loads++;
        const uint8_t return_bank = cpu->program_bank;
        cpu->program_bank = 0x81u;
        const Lufia2ExecutionResult record =
            Lufia2ItemRecordByte(child->memory, cpu);
        cpu->program_bank = return_bank;
        if (record.pc != 0x81f1aau || (uint8_t)cpu->accumulator != 0x20u)
            return 0u;
    } else if (target == 0x8297e3u) {
        child->reject_messages++;
    } else {
        child->other_calls++;
        return 0u;
    }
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
    ChildContext child = {&memory, 0u, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.stack = 0x1ff0u;
    unsigned checks = 0u;

    bus.bytes[LIST_SELECTION] = 4u;
    bus.bytes[INVENTORY_BASE + 8u] = 0x23u;
    bus.bytes[INVENTORY_BASE + 9u] = 0x04u;
    /* Item $023 resolves through a synthetic relative pointer to $96:$D000. */
    bus.bytes[0x96cf69u + 0x23u * 2u] = 0x97u;
    bus.bytes[0x96cf69u + 0x23u * 2u + 1u] = 0u;
    bus.bytes[0x96d000u] = 0x20u;
    const uint16_t original_stack = cpu.stack;
    Lufia2ExecutionResult protected_item = Lufia2MenuShopSellItem(
        &memory, &cpu, dispatch_child, &child);
    if (protected_item.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("protected sale flow", protected_item.flow, LUFIA2_EXECUTION_RETURNED);
    if (!cpu.carry)
        return fail("protected sale carry", cpu.carry, 1u);
    if (read_word(&bus, INVENTORY_BASE + 8u) != 0x0423u)
        return fail("protected sale preserves packed slot",
                    read_word(&bus, INVENTORY_BASE + 8u), 0x0423u);
    if (child.item_record_loads != 1u || child.reject_messages != 1u || child.other_calls != 0u)
        return fail("protected sale child route",
                    child.item_record_loads + child.reject_messages + child.other_calls, 2u);
    if (cpu.stack != original_stack)
        return fail("protected sale stack restore", cpu.stack, original_stack);
    checks += 5u;

    bus.bytes[INVENTORY_BASE + 8u] = 0u;
    bus.bytes[INVENTORY_BASE + 9u] = 0u;
    child.item_record_loads = 0u;
    child.reject_messages = 0u;
    cpu.carry = 0u;
    Lufia2ExecutionResult empty_slot = Lufia2MenuShopSellItem(
        &memory, &cpu, dispatch_child, &child);
    if (empty_slot.flow != LUFIA2_EXECUTION_RETURNED)
        return fail("empty sale flow", empty_slot.flow, LUFIA2_EXECUTION_RETURNED);
    if (!cpu.carry)
        return fail("empty sale carry", cpu.carry, 1u);
    if (child.item_record_loads != 0u || child.reject_messages != 1u)
        return fail("empty sale avoids record load", child.item_record_loads, 0u);
    checks += 3u;

    printf("item shop sell lock test: %u checks passed\n", checks);
    free(bus.bytes);
    return 0;
}
