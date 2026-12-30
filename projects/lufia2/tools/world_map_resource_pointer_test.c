#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    RESOURCE_TABLE_OFFSET = 0x8609ebu,
    RESOURCE_INDEX_TABLE = 0x86ce36u,
    RESOURCE_POINTER_TABLE = 0xcffcbcu
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}

static int RunCase(Bus *bus, const Lufia2Memory *memory, const char *name,
                   uint16_t row_offset, uint16_t resource_index,
                   uint16_t resource_pointer, uint8_t resource_bank) {
    memset(bus->bytes, 0, BUS_SIZE);
    Write16(bus, RESOURCE_TABLE_OFFSET, row_offset);
    Write16(bus, RESOURCE_INDEX_TABLE + row_offset, resource_index);
    const uint32_t pointer_entry = RESOURCE_POINTER_TABLE +
        (uint32_t)resource_index * 3u;
    Write16(bus, pointer_entry, resource_pointer);
    bus->bytes[pointer_entry + 2u] = resource_bank;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapResolveResourcePointer(
        memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869f54u && cpu.x == resource_pointer &&
        cpu.data_bank == resource_bank && bus->bytes[0x10u] == resource_bank &&
        cpu.stack == 0x1ff0u && !cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal && !cpu.carry;
    if (!ok) fprintf(stderr,
        "%s: flow=%u pc=$%06X X=$%04X bank=$%02X dp10=$%02X S=$%04X C=%u\n",
        name, (unsigned)result.flow, (unsigned)result.pc, cpu.x,
        cpu.data_bank, bus->bytes[0x10u], cpu.stack, cpu.carry);
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    checks += (unsigned)RunCase(&bus, &memory, "row 0 / index 0",
        0u, 0u, 0x1234u, 0x7eu);
    checks += (unsigned)RunCase(&bus, &memory, "row 1 / index 1",
        18u, 1u, 0xabcdu, 0x7fu);
    checks += (unsigned)RunCase(&bus, &memory, "row 255 / nonzero triple index",
        255u * 18u, 0x0234u, 0x4567u, 0x7eu);
    free(bus.bytes);
    if (checks != 3u) {
        fprintf(stderr, "world-map resource pointer checks: %u/3 passed\n", checks);
        return 1;
    }
    puts("world-map resource pointer checks: 3 passed (row offsets, triple index, bank)");
    return 0;
}
