#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "lufia2/item.h"

enum {
    ADDRESS_MASK = 0x00ffffffu,
    WRAM = 0x7e0000u,
    EQUIPMENT_BASE = WRAM + 0x1000u,
    EQUIPMENT_SLOT_OFFSET = 0x66u,
    EQUIPMENT_POINTER_DP = 0x2au,
    INVENTORY_BASE = WRAM + 0x0a8du,
    MENU_QUANTITY = WRAM + 0x09cdu,
    ONE_ITEM = 0x0200u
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

static uint16_t read_u16(const TestBus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[canonical_address(address)] |
        ((uint16_t)bus->bytes[canonical_address(address + 1u)] << 8));
}

static void write_u16(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[canonical_address(address)] = (uint8_t)value;
    bus->bytes[canonical_address(address + 1u)] = (uint8_t)(value >> 8);
}

typedef struct UnequipFixture {
    TestBus *bus;
    const Lufia2Memory *memory;
    uint16_t slot_y;
    uint16_t empty_inventory_x;
    uint16_t existing_inventory_x;
    uint16_t inventory_quantity;
    uint8_t existing_stack;
    unsigned selection_calls;
    unsigned stack_search_calls;
    unsigned stack_limit_calls;
    unsigned empty_search_calls;
} UnequipFixture;

static uint8_t unequip_child(void *context, Lufia2CpuState *cpu,
                             uint32_t target, uint32_t site, uint8_t frame) {
    UnequipFixture *fixture = context;
    if (frame == 2u && target == 0x82f703u) {
        cpu->y = fixture->slot_y;
        cpu->carry = 0u;
        ++fixture->selection_calls;
    } else if (frame == 3u && target == 0x82fb1fu) {
        if (fixture->existing_stack) {
            cpu->x = fixture->existing_inventory_x;
            cpu->carry = 0u;
        } else {
            cpu->carry = 1u;
            write_u16(fixture->bus, MENU_QUANTITY, fixture->inventory_quantity);
        }
        ++fixture->stack_search_calls;
    } else if (frame == 2u && target == 0x82faf4u) {
        const Lufia2ExecutionResult result =
            Lufia2InventorySlotAtQuantityLimit(fixture->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED)
            return 0u;
        ++fixture->stack_limit_calls;
    } else if (frame == 2u && target == 0x82fb94u) {
        cpu->x = fixture->empty_inventory_x;
        cpu->carry = 0u;
        ++fixture->empty_search_calls;
    } else {
        (void)site;
        return 0u;
    }
    cpu->stack = (uint16_t)(cpu->stack + frame);
    cpu->program_bank = (uint8_t)(site >> 16);
    return 1u;
}

static void init_cpu(Lufia2CpuState *cpu, TestBus *bus) {
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x82u;
    cpu->data_bank = 0x7eu;
    cpu->stack = 0x1ff0u;
    write_u16(bus, EQUIPMENT_POINTER_DP, 0x1000u);
}

static int fail(const char *label, uint32_t got, uint32_t expected) {
    fprintf(stderr, "%s got=%u expected=%u\n", label, got, expected);
    return 1;
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    unsigned checks = 0u;

    init_cpu(&cpu, &bus);
    UnequipFixture fixture = {
        .bus = &bus, .memory = &memory,
        .slot_y = EQUIPMENT_SLOT_OFFSET + 2u,
        .empty_inventory_x = 18u, .inventory_quantity = 0u
    };
    const uint32_t slot = EQUIPMENT_BASE + fixture.slot_y;
    write_u16(&bus, slot, 0x0207u);
    write_u16(&bus, INVENTORY_BASE + fixture.empty_inventory_x, 0u);
    Lufia2ExecutionResult result = Lufia2InventoryUnequipItem(
        &memory, &cpu, unequip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f922u)
        return fail("unequip success flow", result.pc, 0x82f922u);
    ++checks;
    if (fixture.selection_calls != 1u || fixture.stack_search_calls != 1u ||
        fixture.empty_search_calls != 1u)
        return fail("success child calls", fixture.selection_calls +
            fixture.stack_search_calls + fixture.empty_search_calls, 3u);
    ++checks;
    if (read_u16(&bus, INVENTORY_BASE + fixture.empty_inventory_x) != 0x0207u)
        return fail("returned item packed id", read_u16(
            &bus, INVENTORY_BASE + fixture.empty_inventory_x), 0x0207u);
    ++checks;
    if (read_u16(&bus, slot) != 0u)
        return fail("cleared equipment slot", read_u16(&bus, slot), 0u);
    ++checks;

    init_cpu(&cpu, &bus);
    fixture = (UnequipFixture){
        .bus = &bus, .memory = &memory,
        .slot_y = EQUIPMENT_SLOT_OFFSET + 4u,
        .existing_inventory_x = 40u, .existing_stack = 1u
    };
    const uint32_t stacked_slot = EQUIPMENT_BASE + fixture.slot_y;
    const uint32_t stacked_entry = INVENTORY_BASE + fixture.existing_inventory_x;
    write_u16(&bus, stacked_slot, 0x0207u);
    write_u16(&bus, stacked_entry, 0x0807u);
    result = Lufia2InventoryUnequipItem(&memory, &cpu, unequip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f922u ||
        cpu.carry)
        return fail("existing stack flow", result.pc, 0x82f922u);
    ++checks;
    if (fixture.stack_limit_calls != 1u || fixture.empty_search_calls != 0u)
        return fail("existing stack helper route", fixture.stack_limit_calls +
            fixture.empty_search_calls, 1u);
    ++checks;
    if (read_u16(&bus, stacked_entry) != 0x0a07u)
        return fail("existing stack quantity increment", read_u16(&bus, stacked_entry), 0x0a07u);
    ++checks;
    if (read_u16(&bus, stacked_slot) != 0u)
        return fail("existing stack equipment clear", read_u16(&bus, stacked_slot), 0u);
    ++checks;

    init_cpu(&cpu, &bus);
    fixture = (UnequipFixture){
        .bus = &bus, .memory = &memory,
        .slot_y = EQUIPMENT_SLOT_OFFSET + 6u,
        .existing_inventory_x = 64u, .existing_stack = 1u
    };
    const uint32_t limited_slot = EQUIPMENT_BASE + fixture.slot_y;
    const uint32_t limited_entry = INVENTORY_BASE + fixture.existing_inventory_x;
    write_u16(&bus, limited_slot, 0x0109u);
    write_u16(&bus, limited_entry, 0xc609u);
    result = Lufia2InventoryUnequipItem(&memory, &cpu, unequip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f924u ||
        !cpu.carry)
        return fail("quantity limit failure flow", result.pc, 0x82f924u);
    ++checks;
    if (read_u16(&bus, limited_slot) != 0x0109u ||
        read_u16(&bus, limited_entry) != 0xc609u)
        return fail("quantity limit leaves records", read_u16(&bus, limited_slot), 0x0109u);
    ++checks;
    if (fixture.empty_search_calls != 0u)
        return fail("quantity limit skips empty search", fixture.empty_search_calls, 0u);
    ++checks;

    init_cpu(&cpu, &bus);
    fixture = (UnequipFixture){
        .bus = &bus, .memory = &memory, .slot_y = EQUIPMENT_SLOT_OFFSET,
        .empty_inventory_x = 190u, .inventory_quantity = 96u
    };
    const uint32_t full_slot = EQUIPMENT_BASE + fixture.slot_y;
    write_u16(&bus, full_slot, 0x0112u);
    write_u16(&bus, MENU_QUANTITY, 96u);
    result = Lufia2InventoryUnequipItem(&memory, &cpu, unequip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f924u ||
        !cpu.carry)
        return fail("full inventory failure flow", result.pc, 0x82f924u);
    ++checks;
    if (fixture.empty_search_calls != 0u ||
        read_u16(&bus, full_slot) != 0x0112u)
        return fail("full inventory leaves equipment", read_u16(&bus, full_slot), 0x0112u);
    ++checks;
    if (read_u16(&bus, INVENTORY_BASE + fixture.empty_inventory_x) != 0u)
        return fail("full inventory no write", read_u16(
            &bus, INVENTORY_BASE + fixture.empty_inventory_x), 0u);
    ++checks;

    printf("unequip checks=%u\n", checks);
    free(bus.bytes);
    return 0;
}
