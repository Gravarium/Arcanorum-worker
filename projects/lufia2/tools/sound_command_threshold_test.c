#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/execution.h"
#include "lufia2/system.h"

enum { BUS_SIZE = 0x1000000u, COMMAND_PORT = 0x2140u, MODE_PORT = 0x2142u,
       MODE_MIRROR_PORT = 0x2143u };

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct ChildTrace {
    uint32_t target;
    uint32_t site;
    uint8_t frame_size;
    unsigned calls;
} ChildTrace;

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = (TestBus *)context;
    return bus->bytes[address & 0xffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = (TestBus *)context;
    bus->bytes[address & 0xffffffu] = value;
}

static uint8_t WaitChild(void *context, Lufia2CpuState *cpu, uint32_t target,
                         uint32_t site, uint8_t frame_size) {
    ChildTrace *trace = (ChildTrace *)context;
    trace->target = target;
    trace->site = site;
    trace->frame_size = frame_size;
    ++trace->calls;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return frame_size == 2u && target == 0x809a0au;
}

static int CheckCommand(TestBus *bus, const Lufia2Memory *memory, uint8_t command) {
    Lufia2CpuState cpu;
    ChildTrace trace = {0u, 0u, 0u, 0u};
    memset(&cpu, 0, sizeof cpu);
    memset(bus->bytes, 0, BUS_SIZE);
    bus->bytes[COMMAND_PORT] = 0xa5u;
    bus->bytes[MODE_PORT] = 0xb6u;
    bus->bytes[MODE_MIRROR_PORT] = 0xc7u;
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.accumulator = command;

    const Lufia2ExecutionResult result =
        Lufia2SendSoundCommand(memory, &cpu, WaitChild, &trace);
    const int accepted = command < 0x8fu;
    const uint8_t expected_command = accepted ? command : 0xa5u;
    const uint8_t expected_mode = accepted ? 4u : 0xb6u;
    const uint8_t expected_mirror = accepted ? 4u : 0xc7u;
    const unsigned expected_calls = accepted ? 1u : 0u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x809553u && (uint8_t)cpu.accumulator == command &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u &&
        bus->bytes[COMMAND_PORT] == expected_command &&
        bus->bytes[MODE_PORT] == expected_mode &&
        bus->bytes[MODE_MIRROR_PORT] == expected_mirror &&
        trace.calls == expected_calls &&
        (!accepted || (trace.target == 0x809a0au && trace.site == 0x80954eu &&
                       trace.frame_size == 2u));
    if (!ok) {
        fprintf(stderr, "command $%02x failed: flow=%u pc=$%06x A=$%02x S=$%04x ports=%02x,%02x,%02x child=%u/$%06x/%u\n",
                command, (unsigned)result.flow, result.pc,
                (unsigned)(uint8_t)cpu.accumulator, cpu.stack,
                bus->bytes[COMMAND_PORT], bus->bytes[MODE_PORT],
                bus->bytes[MODE_MIRROR_PORT], trace.calls, trace.target,
                trace.frame_size);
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
    const uint8_t cases[] = {0x00u, 0x8eu, 0x8fu, 0xffu};
    for (unsigned i = 0u; i < sizeof cases / sizeof cases[0]; ++i) {
        if (!CheckCommand(&bus, &memory, cases[i])) {
            free(bus.bytes);
            return 1;
        }
    }
    puts("sound command threshold checks: 4 passed (accepted $00/$8E, rejected $8F/$FF, ports, callback and CPU return)");
    free(bus.bytes);
    return 0;
}
