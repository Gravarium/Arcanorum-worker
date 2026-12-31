#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/execution.h"
#include "lufia2/system.h"
#include "system/wram.h"

enum { BUS_SIZE = 0x1000000u };

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct ChildTrace {
    uint32_t target;
    uint32_t site;
    uint8_t frame_size;
    unsigned calls;
} ChildTrace;

static uint32_t NormalizeAddress(uint32_t address) {
    const uint32_t bank = (address >> 16) & 0xffu;
    const uint32_t offset = address & 0xffffu;
    if ((bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0xffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = (TestBus *)context;
    return bus->bytes[NormalizeAddress(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = (TestBus *)context;
    bus->bytes[NormalizeAddress(address)] = value;
}

static uint8_t SoundChild(void *context, Lufia2CpuState *cpu, uint32_t target,
                          uint32_t site, uint8_t frame_size) {
    ChildTrace *trace = (ChildTrace *)context;
    trace->target = target;
    trace->site = site;
    trace->frame_size = frame_size;
    ++trace->calls;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return target == 0x80953bu && frame_size == 3u;
}

static int CheckFlags(TestBus *bus, const Lufia2Memory *memory, uint8_t flags) {
    Lufia2CpuState cpu;
    ChildTrace trace = {0u, 0u, 0u, 0u};
    memset(&cpu, 0, sizeof cpu);
    memset(bus->bytes, 0, BUS_SIZE);
    bus->bytes[0x7e0000u | WRAM_FIELD_MAP_FLAGS] = flags;
    bus->bytes[0x7e0000u | WRAM_SOUND_COMMAND] = 0x55u;
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.accumulator = 0x63u;

    const Lufia2ExecutionResult result =
        Lufia2SendImmediateSound(memory, &cpu, SoundChild, &trace);
    const int should_send = (flags & 0x02u) == 0u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x848789u && trace.calls == (unsigned)should_send &&
        (!should_send || (trace.target == 0x80953bu && trace.site == 0x84877fu &&
                          trace.frame_size == 3u)) &&
        bus->bytes[0x7e0000u | WRAM_SOUND_COMMAND] == (should_send ? 0xffu : 0x55u) &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    if (!ok) {
        fprintf(stderr, "map flags $%02x failed: flow=%u pc=$%06x child=%u/$%06x/%u command=$%02x S=$%04x DBR=$%02x\n",
                flags, (unsigned)result.flow, result.pc, trace.calls,
                trace.target, trace.frame_size,
                bus->bytes[0x7e0000u | WRAM_SOUND_COMMAND], cpu.stack,
                cpu.data_bank);
        return 0;
    }
    return 1;
}

int main(void) {
    TestBus bus = {0};
    Lufia2Memory memory;
    bus.bytes = (uint8_t *)calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};
    const uint8_t cases[] = {0x00u, 0x02u, 0xfdu};
    for (unsigned i = 0u; i < sizeof cases / sizeof cases[0]; ++i) {
        if (!CheckFlags(&bus, &memory, cases[i])) {
            free(bus.bytes);
            return 1;
        }
    }
    puts("immediate sound gate checks: 3 passed (map flag $02 gate, helper call, command clear and CPU return)");
    free(bus.bytes);
    return 0;
}
