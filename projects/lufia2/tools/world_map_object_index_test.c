#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>

typedef struct Bus {
    uint8_t multiplier_a;
    uint8_t multiplier_b;
    uint16_t product;
    uint8_t direct_page[4];
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    const Bus *bus = context;
    switch (address & 0xffffu) {
    case 0x4216u: return (uint8_t)bus->product;
    case 0x4217u: return (uint8_t)(bus->product >> 8);
    case 0x0002u: return bus->direct_page[2];
    case 0x0003u: return bus->direct_page[3];
    default: return 0u;
    }
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    switch (address & 0xffffu) {
    case 0x4202u: bus->multiplier_a = value; break;
    case 0x4203u:
        bus->multiplier_b = value;
        bus->product = (uint16_t)((uint16_t)bus->multiplier_a * value);
        break;
    case 0x0002u: bus->direct_page[2] = value; break;
    case 0x0003u: bus->direct_page[3] = value; break;
    default: break;
    }
}

int main(void) {
    Bus bus = {0u, 0u, 0u, {0u, 0u, 0u, 0u}};
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (unsigned id = 0u; id <= 0xffu; ++id) {
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x86u;
        cpu.data_bank = 0x86u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator = (uint16_t)id;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        bus.multiplier_a = 0u;
        bus.multiplier_b = 0u;
        bus.product = 0u;
        const Lufia2ExecutionResult result =
            Lufia2WorldMapIndexObjectRecord(&memory, &cpu);
        const uint16_t expected = (uint16_t)(0x1469u + id * 0x1du);
        if (result.flow != LUFIA2_EXECUTION_RETURNED ||
            result.pc != 0x86e71du || cpu.x != expected ||
            cpu.stack != 0x1ff0u || cpu.data_bank != 0x86u ||
            !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
            fprintf(stderr,
                "object id $%02X: flow=%u pc=$%06X X=$%04X expected=$%04X\n",
                id, (unsigned)result.flow, (unsigned)result.pc,
                cpu.x, expected);
            return 1;
        }
        ++passed;

        cpu.accumulator = (uint16_t)id;
        cpu.x = 0xa55au;
        bus.direct_page[2] = 0u;
        bus.direct_page[3] = 0u;
        const Lufia2ExecutionResult selected =
            Lufia2WorldMapSelectObjectRecord(&memory, &cpu);
        if (selected.flow != LUFIA2_EXECUTION_RETURNED ||
            selected.pc != 0x86e708u || cpu.accumulator != expected ||
            cpu.x != 0xa55au || bus.direct_page[2] != (uint8_t)expected ||
            bus.direct_page[3] != (uint8_t)(expected >> 8) ||
            cpu.stack != 0x1ff0u || cpu.data_bank != 0x86u ||
            !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
            fprintf(stderr,
                "select object id $%02X: flow=%u pc=$%06X A=$%04X ptr=$%02X%02X expected=$%04X\n",
                id, (unsigned)selected.flow, (unsigned)selected.pc,
                cpu.accumulator, bus.direct_page[3], bus.direct_page[2], expected);
            return 1;
        }
        ++passed;
    }
    printf("world-map object index checks: %u passed (both helpers, all byte IDs, 29-byte stride)\n",
           passed);
    return 0;
}
