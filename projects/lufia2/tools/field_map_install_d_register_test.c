#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1u << 24, RESET_BYTES = 48u, POINTS = 64u,
       VALUE_BYTES = 32u };
typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint16_t multiply_result;
    unsigned reset_calls;
    unsigned resource_service_calls;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    const uint16_t port = (uint16_t)address;
    if (port == 0x4216u) return (uint8_t)bus->multiply_result;
    if (port == 0x4217u) return (uint8_t)(bus->multiply_result >> 8u);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    const uint16_t port = (uint16_t)address;
    if (port == 0x4202u) bus->multiply_a = value;
    else if (port == 0x4203u)
        bus->multiply_result = (uint16_t)bus->multiply_a * value;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t ResourceChild(void *context, Lufia2CpuState *cpu,
                             uint32_t target, uint32_t site,
                             uint8_t frame_size) {
    Bus *bus = context;
    (void)site;
    if (target == 0x808e9du && frame_size == 3u) {
        bus->bytes[WRAM_FIELD_LAYER_WIDTH + 2u] = 1u;
        bus->bytes[WRAM_FIELD_LAYER_HEIGHT + 2u] = 2u;
    } else if (!((target == 0x80ecf2u || target == 0x80ebaau ||
                  target == 0x80ec98u || target == 0x80ec78u ||
                  target == 0x80ec18u) && (frame_size == 2u || frame_size == 3u))) {
        return 0u;
    }
    ++bus->resource_service_calls;
    const Lufia2Memory memory = {Read, Write, bus, NULL, NULL};
    if (frame_size == 2u) SimulateRtsFrame(&memory, cpu);
    else SimulateRtlFrame(&memory, cpu);
    return 1u;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Bus *bus = context;
    (void)site;
    if (target == 0x80eae7u && frame_size == 3u) {
        const uint8_t caller_bank = cpu->program_bank;
        cpu->program_bank = 0x80u;
        const Lufia2Memory memory = {Read, Write, bus, NULL, NULL};
        const Lufia2ExecutionResult loaded = Lufia2FieldLoadMapResources(
            &memory, cpu, ResourceChild, bus);
        cpu->program_bank = caller_bank;
        if (loaded.flow != LUFIA2_EXECUTION_RETURNED ||
            loaded.pc != 0x80eba9u || bus->resource_service_calls != 6u)
            return 0u;
    } else if (target == 0x83b581u && frame_size == 2u) {
        ++bus->reset_calls;
        const Lufia2Memory memory = {Read, Write, bus, NULL, NULL};
        const Lufia2ExecutionResult reset =
            Lufia2FieldResetMapEventState(&memory, cpu);
        if (reset.flow != LUFIA2_EXECUTION_RETURNED || reset.pc != 0x83b5acu)
            return 0u;
    } else if (!((target == 0x80ea5bu && frame_size == 3u) ||
                 ((target == 0x8386eau || target == 0x838728u) &&
                  frame_size == 2u))) {
        return 0u;
    }
    const Lufia2Memory memory = {Read, Write, bus, NULL, NULL};
    if (frame_size == 2u) SimulateRtsFrame(&memory, cpu);
    else SimulateRtlFrame(&memory, cpu);
    return 1u;
}

static int Run(uint16_t direct_page) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.direct_page = direct_page;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0x5au;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[WRAM_FIELD_MAP_FLAGS] = 0u;
    memset(&bus.bytes[0x7fd104u], 0xccu, RESET_BYTES);
    memset(&bus.bytes[0x7fd1a3u], 0xccu, 4u * POINTS);

    const Lufia2ExecutionResult installed =
        Lufia2FieldInstallMap(&memory, &cpu, Child, NULL, &bus);
    const uint8_t fill = (uint8_t)direct_page;
    int ok = installed.flow == LUFIA2_EXECUTION_RETURNED &&
        installed.pc == 0x83b580u && bus.reset_calls == 1u &&
        bus.resource_service_calls == 6u &&
        cpu.direct_page == direct_page && cpu.stack == 0x1ff0u;
    for (unsigned i = 0u; i < RESET_BYTES; ++i)
        ok &= bus.bytes[0x7fd104u + i] == fill;
    for (unsigned array = 0u; array < 4u; ++array)
        for (unsigned i = 0u; i < POINTS; ++i)
            ok &= bus.bytes[0x7fd1a3u + array * POINTS + i] == fill;
    for (unsigned i = 0u; i < VALUE_BYTES; ++i)
        ok &= bus.bytes[0x7fd114u + i] == fill;
    if (!ok)
        fprintf(stderr, "map install D=$%04X flow=%u pc=$%06X reset=%u final-D=$%04X S=$%04X\n",
                direct_page, installed.flow, installed.pc, bus.reset_calls,
                cpu.direct_page, cpu.stack);
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!Run(0u) || !Run(0x12a5u)) return 1;
    puts("map install D-register: 2 passed (actual installer/resource loader/reset preserve D; synthetic resource services; TDC fill is D low byte)");
    return 0;
}
