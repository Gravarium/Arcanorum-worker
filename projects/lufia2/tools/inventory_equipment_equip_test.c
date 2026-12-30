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
    INVENTORY_BASE = WRAM + 0x0a8du
};

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct EquipFixture {
    TestBus *bus;
    const Lufia2Memory *memory;
    unsigned subtract_calls;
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
    if (target != 0x82fad0u || frame != 2u)
        return 0u;
    const Lufia2ExecutionResult result =
        Lufia2ItemSubtractSlotQuantity(fixture->memory, cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return 0u;
    ++fixture->subtract_calls;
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
    printf("equip checks=%u\n", checks);
    free(bus.bytes);
    return 0;
}
