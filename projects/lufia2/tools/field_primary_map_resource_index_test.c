#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, DP_MAP_TABLE_OFFSET = 0x22, DP_MAP_RESOURCE_ID = 0x54 };
typedef struct Bus {
    uint8_t *bytes;
    unsigned primary_load_calls;
    uint16_t section_flags_offset;
    uint16_t primary_resource_id;
    const Lufia2Memory *memory;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint16_t ReadDp16(const Bus *bus, uint16_t address) {
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}

static uint8_t ReturnChild(void *context, Lufia2CpuState *cpu,
                           uint32_t target, uint32_t site, uint8_t frame) {
    Bus *bus = context;
    (void)site;
    if (target == 0x808e9du && bus->primary_load_calls++ == 0u) {
        bus->section_flags_offset = ReadDp16(bus, DP_MAP_TABLE_OFFSET);
        bus->primary_resource_id = ReadDp16(bus, DP_MAP_RESOURCE_ID);
    }
    if (frame == 3u) SimulateRtlFrame(bus->memory, cpu);
    else SimulateRtsFrame(bus->memory, cpu);
    return 1u;
}

int main(void) {
    static const struct { uint8_t map_id; uint16_t resource_id; } cases[] = {
        {0x00u, 0x003fu}, {0x4du, 0x008cu},
        {0xe7u, 0x0126u}, {0xebu, 0x012au}, {0xffu, 0x013eu}
    };
    Bus bus = { calloc(BUS_SIZE, 1u), 0u, 0u, 0u, NULL };
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    bus.memory = &memory;
    unsigned checks = 0u;

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        memset(bus.bytes, 0, BUS_SIZE);
        bus.primary_load_calls = 0u;
        bus.section_flags_offset = 0u;
        bus.primary_resource_id = 0u;
        Lufia2CpuState cpu;
        memset(&cpu, 0, sizeof(cpu));
        cpu.accumulator = cases[i].map_id;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        cpu.program_bank = 0x80u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;

        const Lufia2ExecutionResult result = Lufia2FieldLoadMapResources(
            &memory, &cpu, ReturnChild, &bus);
        const uint16_t expected_flags_offset = (uint16_t)cases[i].map_id * 2u;
        if (result.flow != LUFIA2_EXECUTION_RETURNED ||
            bus.primary_load_calls != 1u ||
            bus.primary_resource_id != cases[i].resource_id ||
            bus.section_flags_offset != expected_flags_offset) {
            fprintf(stderr,
                    "map $%02X: flow=%u primary calls=%u resource=$%04X expected=$%04X flags-offset=$%04X expected=$%04X\n",
                    cases[i].map_id, (unsigned)result.flow, bus.primary_load_calls,
                    bus.primary_resource_id, cases[i].resource_id,
                    bus.section_flags_offset, expected_flags_offset);
            free(bus.bytes);
            return 1;
        }
        checks += 3u;
    }
    printf("primary map resource source checks: %u passed (resource=map+$3F; independent flags offset=2*map)\n",
           checks);
    free(bus.bytes);
    return 0;
}
