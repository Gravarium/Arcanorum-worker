#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core/cpu_internal.h"
#include "lufia2/battle.h"

enum {
    BUS_SIZE = 1 << 24,
    MAP_ID = 0x05acu,
    MAP_ENCOUNTER_TABLE = 0x97b9acu,
    CAVE_ENCOUNTER_TABLE = 0x7ff966u,
    CAVE_MAP_ID = 0xf0u,
    ENCOUNTER_CHILD = 0x81839fu
};

typedef struct TestBus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint8_t multiply_b;
    uint16_t product;
} TestBus;

typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t encounter_index;
    uint16_t record_offset;
    uint8_t data_bank;
} ChildState;

static uint32_t bus_address(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (bank >= 0x80u && bank <= 0xbfu) {
        if (offset < 0x2000u)
            return offset;
        if (offset >= 0x2000u && offset < 0x6000u)
            return offset;
    }
    return address;
}

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = context;
    address = bus_address(address);
    if (address == 0x4216u) return (uint8_t)bus->product;
    if (address == 0x4217u) return (uint8_t)(bus->product >> 8);
    return bus->bytes[address];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    address = bus_address(address);
    if (address == 0x4202u) bus->multiply_a = value;
    else if (address == 0x4203u) {
        bus->multiply_b = value;
        bus->product = (uint16_t)(bus->multiply_a * bus->multiply_b);
    }
    bus->bytes[address] = value;
}

static void write16(TestBus *bus, uint32_t address, uint16_t value) {
    write_byte(bus, address, (uint8_t)value);
    write_byte(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint8_t encounter_child(void *context, Lufia2CpuState *cpu,
    uint32_t target, uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    if (target != ENCOUNTER_CHILD || site != 0x818394u || frame_size != 2u)
        return 0u;
    ++child->calls;
    child->encounter_index = (uint8_t)cpu->accumulator;
    child->record_offset = cpu->x;
    child->data_bank = cpu->data_bank;
    SimulateRtsFrame(child->memory, cpu);
    return 1u;
}

static int fail(const char *label, unsigned got, unsigned expected) {
    fprintf(stderr, "%s got=%u expected=%u\n", label, got, expected);
    return 1;
}

static int run_case(TestBus *bus, const Lufia2Memory *memory,
                    unsigned map_id, unsigned slot, unsigned expected_index,
                    unsigned expected_offset) {
    memset(bus->bytes, 0, BUS_SIZE);
    Lufia2CpuState cpu = {0};
    ChildState child = {memory, 0u, 0u, 0u, 0u};
    cpu.program_bank = 0x81u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = (uint16_t)slot;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus->multiply_a = 0u;
    bus->multiply_b = 0u;
    bus->product = 0u;

    bus->bytes[MAP_ID] = (uint8_t)map_id;
    if (map_id == CAVE_MAP_ID) {
        bus->bytes[CAVE_ENCOUNTER_TABLE + slot] = (uint8_t)expected_index;
    } else {
        const uint16_t map_base = 0x0300u;
        write16(bus, MAP_ENCOUNTER_TABLE + 2u * map_id, map_base);
        bus->bytes[MAP_ENCOUNTER_TABLE + map_base + slot] =
            (uint8_t)expected_index;
    }

    const uint16_t original_stack = cpu.stack;
    const Lufia2ExecutionResult result = Lufia2FieldGenerateEncounter(
        memory, &cpu, encounter_child, &child);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81839eu)
        return fail("field encounter return", result.pc, 0x81839eu);
    if (child.calls != 1u)
        return fail("encounter generator child calls", child.calls, 1u);
    if (child.encounter_index != expected_index)
        return fail("selected encounter index", child.encounter_index, expected_index);
    if (child.record_offset != expected_offset)
        return fail("ten-byte record offset", child.record_offset, expected_offset);
    if (child.data_bank != 0x97u)
        return fail("selector bank", child.data_bank, 0x97u);
    if (cpu.stack != original_stack || cpu.accumulator != slot || cpu.data_bank != 0u)
        return fail("caller state restored", cpu.stack, original_stack);
    if (bus->product != slot * 10u)
        return fail("hardware slot multiply", bus->product, slot * 10u);
    return 0;
}

int main(void) {
    TestBus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    int failed = 0;
    failed |= run_case(&bus, &memory, 5u, 3u, 0x12u, 30u);
    failed |= run_case(&bus, &memory, 5u, 31u, 0x1bu, 310u);
    failed |= run_case(&bus, &memory, CAVE_MAP_ID, 31u, 0x07u, 310u);

    Lufia2CpuState invalid = {0};
    invalid.program_bank = 0x81u;
    invalid.stack = 0x1ff0u;
    invalid.accumulator = 32u;
    invalid.accumulator_is_8_bit = 1u;
    invalid.index_is_8_bit = 0u;
    ChildState child = {&memory, 0u, 0u, 0u, 0u};
    const Lufia2ExecutionResult rejected = Lufia2FieldGenerateEncounter(
        &memory, &invalid, encounter_child, &child);
    if (rejected.flow != LUFIA2_EXECUTION_BOUNDARY || child.calls != 0u)
        failed |= fail("slot 32 rejection", child.calls, 0u);

    if (!failed)
        puts("field encounter selection test: 22 checks passed");
    free(bus.bytes);
    return failed ? 1 : 0;
}
