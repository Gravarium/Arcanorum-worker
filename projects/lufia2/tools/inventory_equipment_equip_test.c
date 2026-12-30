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
    MENU_REPLACEMENT_ITEM = WRAM + 0x09cfu
};

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct EquipFixture {
    TestBus *bus;
    const Lufia2Memory *memory;
    uint16_t old_stack_x;
    uint16_t empty_inventory_x;
    uint8_t merge_old_stack;
    unsigned subtract_calls;
    unsigned merge_calls;
    unsigned empty_search_calls;
    unsigned swap_calls;
} EquipFixture;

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

static uint8_t equip_child(void *context, Lufia2CpuState *cpu,
                           uint32_t target, uint32_t site, uint8_t frame) {
    EquipFixture *fixture = context;
    Lufia2ExecutionResult result;
    if (target == 0x82fb1fu && frame == 3u) {
        if (fixture->merge_old_stack) {
            cpu->x = fixture->old_stack_x;
            cpu->carry = 0u;
        } else {
            cpu->carry = 1u;
        }
        cpu->stack = (uint16_t)(cpu->stack + frame);
        cpu->program_bank = (uint8_t)(site >> 16);
        ++fixture->merge_calls;
        return 1u;
    }
    if (target == 0x82faf4u && frame == 2u) {
        result = Lufia2InventorySlotAtQuantityLimit(fixture->memory, cpu);
    } else if (target == 0x82fb94u && frame == 2u) {
        result = Lufia2InventoryFindEmptySlot(fixture->memory, cpu);
        if (result.flow == LUFIA2_EXECUTION_RETURNED)
            ++fixture->empty_search_calls;
    } else if (target == 0x82f9b6u && frame == 2u) {
        result = Lufia2InventorySwapEquipmentSlot(fixture->memory, cpu);
        if (result.flow == LUFIA2_EXECUTION_RETURNED)
            ++fixture->swap_calls;
    } else if (target == 0x82faa0u && frame == 2u) {
        result = Lufia2InventoryIncreaseSlotQuantity(fixture->memory, cpu);
        if (result.flow == LUFIA2_EXECUTION_RETURNED)
            ++fixture->merge_calls;
    } else if (target == 0x82fad0u && frame == 2u) {
        result = Lufia2ItemSubtractSlotQuantity(fixture->memory, cpu);
        if (result.flow == LUFIA2_EXECUTION_RETURNED)
            ++fixture->subtract_calls;
    } else {
        return 0u;
    }
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return 0u;
    cpu->stack = (uint16_t)(cpu->stack + frame);
    cpu->program_bank = (uint8_t)(site >> 16);
    return 1u;
}

static int fail(const char *label, uint32_t got, uint32_t expected) {
    fprintf(stderr, "%s got=%u expected=%u\n", label, got, expected);
    return 1;
}

static void init_cpu(Lufia2CpuState *cpu, TestBus *bus, uint16_t index,
                     uint16_t slot_y) {
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x82u;
    cpu->data_bank = 0x7eu;
    cpu->stack = 0x1ff0u;
    cpu->x = index;
    cpu->y = slot_y;
    write_u16(bus, EQUIPMENT_POINTER_DP, 0x1000u);
}

int main(void) {
    TestBus bus = {calloc(1u, 1u << 24)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    const uint16_t inventory_x = 32u;
    const uint16_t slot_y = EQUIPMENT_SLOT_OFFSET + 4u;
    const uint32_t slot = EQUIPMENT_BASE + slot_y;
    const uint32_t entry = INVENTORY_BASE + inventory_x;
    unsigned checks = 0u;

    init_cpu(&cpu, &bus, inventory_x, slot_y);
    EquipFixture fixture = {.bus = &bus, .memory = &memory};
    write_u16(&bus, entry, 0x0605u);
    Lufia2ExecutionResult result = Lufia2InventoryEquipItem(
        &memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f97au ||
        cpu.carry)
        return fail("equip flow", result.pc, 0x82f97au);
    ++checks;
    if (fixture.subtract_calls != 1u)
        return fail("quantity helper calls", fixture.subtract_calls, 1u);
    ++checks;
    if (read_u16(&bus, slot) != 5u)
        return fail("equipped masked item ID", read_u16(&bus, slot), 5u);
    ++checks;
    if (read_u16(&bus, entry) != 0x0405u)
        return fail("decremented selected stack", read_u16(&bus, entry), 0x0405u);
    ++checks;

    init_cpu(&cpu, &bus, inventory_x, slot_y);
    fixture.subtract_calls = 0u;
    write_u16(&bus, slot, 0u);
    write_u16(&bus, entry, 0x0209u);
    result = Lufia2InventoryEquipItem(&memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f97au)
        return fail("last-item equip flow", result.pc, 0x82f97au);
    ++checks;
    if (read_u16(&bus, slot) != 9u || read_u16(&bus, entry) != 0u)
        return fail("last-item transfer", read_u16(&bus, entry), 0u);
    ++checks;

    init_cpu(&cpu, &bus, inventory_x, slot_y);
    fixture = (EquipFixture){
        .bus = &bus, .memory = &memory, .old_stack_x = 40u,
        .merge_old_stack = 1u
    };
    const uint32_t old_stack = INVENTORY_BASE + fixture.old_stack_x;
    write_u16(&bus, slot, 7u);
    write_u16(&bus, old_stack, 0x0807u);
    write_u16(&bus, entry, 0x0605u);
    result = Lufia2InventoryEquipItem(&memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f97au ||
        cpu.carry)
        return fail("replace existing stack flow", result.pc, 0x82f97au);
    ++checks;
    if (read_u16(&bus, slot) != 5u || read_u16(&bus, old_stack) != 0x0a07u ||
        read_u16(&bus, entry) != 0x0405u)
        return fail("replace stack transaction", read_u16(&bus, old_stack), 0x0a07u);
    ++checks;
    if (fixture.merge_calls != 2u || fixture.subtract_calls != 1u)
        return fail("replace helper calls", fixture.merge_calls +
            fixture.subtract_calls, 3u);
    ++checks;

    init_cpu(&cpu, &bus, inventory_x, slot_y);
    fixture = (EquipFixture){
        .bus = &bus, .memory = &memory, .empty_inventory_x = 54u
    };
    for (uint16_t i = 0u; i < 96u; ++i)
        write_u16(&bus, INVENTORY_BASE + 2u * i, 0x0201u);
    write_u16(&bus, slot, 7u);
    write_u16(&bus, entry, 0x0605u);
    write_u16(&bus, INVENTORY_BASE + fixture.empty_inventory_x, 0u);
    result = Lufia2InventoryEquipItem(&memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f97au ||
        cpu.carry)
        return fail("free-slot replacement flow", result.pc, 0x82f97au);
    ++checks;
    if (read_u16(&bus, slot) != 5u ||
        read_u16(&bus, INVENTORY_BASE + fixture.empty_inventory_x) != 0x0207u ||
        read_u16(&bus, entry) != 0x0405u)
        return fail("free-slot replacement transfer", read_u16(
            &bus, INVENTORY_BASE + fixture.empty_inventory_x), 0x0207u);
    ++checks;
    if (fixture.empty_search_calls != 1u)
        return fail("free-slot search call", fixture.empty_search_calls, 1u);
    ++checks;

    init_cpu(&cpu, &bus, inventory_x, slot_y);
    fixture = (EquipFixture){.bus = &bus, .memory = &memory};
    for (uint16_t i = 0u; i < 96u; ++i)
        write_u16(&bus, INVENTORY_BASE + 2u * i, 0x0201u);
    write_u16(&bus, slot, 7u);
    write_u16(&bus, entry, 0x0205u);
    write_u16(&bus, MENU_QUANTITY, 96u);
    result = Lufia2InventoryEquipItem(&memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f97au ||
        cpu.carry)
        return fail("full-inventory swap flow", result.pc, 0x82f97au);
    ++checks;
    if (read_u16(&bus, slot) != 5u || read_u16(&bus, entry) != 0x0207u)
        return fail("full-inventory swap transfer", read_u16(&bus, entry), 0x0207u);
    ++checks;
    if (fixture.swap_calls != 1u || fixture.empty_search_calls != 0u)
        return fail("direct swap route", fixture.swap_calls +
            fixture.empty_search_calls, 1u);
    ++checks;

    init_cpu(&cpu, &bus, inventory_x, slot_y);
    fixture = (EquipFixture){
        .bus = &bus, .memory = &memory, .old_stack_x = 40u,
        .merge_old_stack = 1u
    };
    const uint32_t limited_old_stack = INVENTORY_BASE + fixture.old_stack_x;
    write_u16(&bus, slot, 7u);
    write_u16(&bus, limited_old_stack, 0xc607u);
    write_u16(&bus, entry, 0x0605u);
    result = Lufia2InventoryEquipItem(&memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f97cu ||
        !cpu.carry)
        return fail("old-stack limit failure", result.pc, 0x82f97cu);
    ++checks;
    if (read_u16(&bus, slot) != 7u || read_u16(&bus, limited_old_stack) != 0xc607u ||
        read_u16(&bus, entry) != 0x0605u)
        return fail("old-stack limit preserves records", read_u16(&bus, slot), 7u);
    ++checks;

    init_cpu(&cpu, &bus, inventory_x, slot_y);
    fixture = (EquipFixture){.bus = &bus, .memory = &memory};
    for (uint16_t i = 0u; i < 96u; ++i)
        write_u16(&bus, INVENTORY_BASE + 2u * i, 0x0201u);
    write_u16(&bus, slot, 7u);
    write_u16(&bus, entry, 0x0605u);
    write_u16(&bus, MENU_QUANTITY, 96u);
    result = Lufia2InventoryEquipItem(&memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f97cu ||
        !cpu.carry)
        return fail("full-inventory replacement failure", result.pc, 0x82f97cu);
    ++checks;
    if (read_u16(&bus, slot) != 7u || read_u16(&bus, entry) != 0x0605u)
        return fail("full-inventory replacement preserves records",
            read_u16(&bus, slot), 7u);
    ++checks;
    if (fixture.empty_search_calls != 1u)
        return fail("full-inventory empty search", fixture.empty_search_calls, 1u);
    ++checks;

    init_cpu(&cpu, &bus, 0u, slot_y);
    fixture = (EquipFixture){
        .bus = &bus, .memory = &memory, .old_stack_x = 40u,
        .merge_old_stack = 1u
    };
    write_u16(&bus, slot, 7u);
    write_u16(&bus, INVENTORY_BASE + fixture.old_stack_x, 0x0807u);
    write_u16(&bus, MENU_REPLACEMENT_ITEM, 5u);
    result = Lufia2InventoryReplaceEquipment(&memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f9b3u ||
        cpu.carry)
        return fail("shop replace existing stack flow", result.pc, 0x82f9b3u);
    ++checks;
    if (read_u16(&bus, slot) != 5u ||
        read_u16(&bus, INVENTORY_BASE + fixture.old_stack_x) != 0x0a07u)
        return fail("shop replace existing stack mutation", read_u16(&bus, slot), 5u);
    ++checks;
    if (fixture.empty_search_calls != 0u)
        return fail("shop replace merge avoids free search", fixture.empty_search_calls, 0u);
    ++checks;

    init_cpu(&cpu, &bus, 0u, slot_y);
    fixture = (EquipFixture){
        .bus = &bus, .memory = &memory, .empty_inventory_x = 54u
    };
    for (uint16_t i = 0u; i < 96u; ++i)
        write_u16(&bus, INVENTORY_BASE + 2u * i, 0x0201u);
    write_u16(&bus, slot, 9u);
    write_u16(&bus, INVENTORY_BASE + fixture.empty_inventory_x, 0u);
    write_u16(&bus, MENU_REPLACEMENT_ITEM, 11u);
    write_u16(&bus, MENU_QUANTITY, 95u);
    result = Lufia2InventoryReplaceEquipment(&memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f9b3u ||
        cpu.carry)
        return fail("shop replace free slot flow", result.pc, 0x82f9b3u);
    ++checks;
    if (read_u16(&bus, slot) != 11u ||
        read_u16(&bus, INVENTORY_BASE + fixture.empty_inventory_x) != 0x0209u)
        return fail("shop replace free slot mutation", read_u16(
            &bus, INVENTORY_BASE + fixture.empty_inventory_x), 0x0209u);
    ++checks;
    if (fixture.empty_search_calls != 1u)
        return fail("shop replace free search", fixture.empty_search_calls, 1u);
    ++checks;

    init_cpu(&cpu, &bus, 0u, slot_y);
    fixture = (EquipFixture){.bus = &bus, .memory = &memory};
    for (uint16_t i = 0u; i < 96u; ++i)
        write_u16(&bus, INVENTORY_BASE + 2u * i, 0x0201u);
    write_u16(&bus, slot, 9u);
    write_u16(&bus, MENU_REPLACEMENT_ITEM, 11u);
    write_u16(&bus, MENU_QUANTITY, 96u);
    result = Lufia2InventoryReplaceEquipment(&memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f9b5u ||
        !cpu.carry)
        return fail("shop replace full failure flow", result.pc, 0x82f9b5u);
    ++checks;
    if (read_u16(&bus, slot) != 9u || fixture.empty_search_calls != 0u)
        return fail("shop replace full failure preserves slot", read_u16(&bus, slot), 9u);
    ++checks;

    init_cpu(&cpu, &bus, 0u, slot_y);
    fixture = (EquipFixture){.bus = &bus, .memory = &memory};
    write_u16(&bus, slot, 0u);
    write_u16(&bus, MENU_REPLACEMENT_ITEM, 12u);
    result = Lufia2InventoryReplaceEquipment(&memory, &cpu, equip_child, &fixture);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82f9b3u ||
        cpu.carry)
        return fail("shop replace empty slot flow", result.pc, 0x82f9b3u);
    ++checks;
    if (read_u16(&bus, slot) != 12u)
        return fail("shop replace empty slot mutation", read_u16(&bus, slot), 12u);
    ++checks;
    printf("equip checks=%u\n", checks);
    free(bus.bytes);
    return 0;
}
