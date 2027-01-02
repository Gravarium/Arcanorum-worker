#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/execution.h"
#include "lufia2/system.h"

enum { BUS_SIZE = 0x1000000u };

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct ChildTrace { uint32_t targets[16]; uint32_t sites[16]; unsigned count; } ChildTrace;

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = (TestBus *)context;
    return bus->bytes[address & 0xffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = (TestBus *)context;
    bus->bytes[address & 0xffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildTrace *trace = (ChildTrace *)context;
    (void)cpu;
    if ((frame_size != 2u && frame_size != 3u) || trace->count >= 16u) return 0u;
    trace->targets[trace->count] = target;
    trace->sites[trace->count] = site;
    trace->count++;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return 1u;
}

int main(void) {
    TestBus bus = {0};
    ChildTrace trace = {0};
    Lufia2Memory memory;
    Lufia2CpuState cpu;
    bus.bytes = (uint8_t *)calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};
    memset(&cpu, 0, sizeof(cpu));
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[0x7e09f0u] = 0x5au;
    bus.bytes[0x7f0000u] = 0xa5u;

    const Lufia2ExecutionResult result =
        Lufia2PartyResetDefaultRecords(&memory, &cpu, Child, &trace);
    const uint32_t expected[] = {
        0x81ee94u, 0x81ee94u, 0x81ee94u, 0x81ee94u,
        0x81ee94u, 0x81ee94u, 0x81ee94u, 0x81f1c5u, 0x82994eu
    };
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x81ed8du &&
        trace.count == sizeof(expected) / sizeof(expected[0]) &&
        bus.bytes[0x7e09f0u] == 0x5au && bus.bytes[0x7f0000u] == 0xa5u &&
        cpu.data_bank == 0x7eu && cpu.stack == 0x1ff0u;
    for (unsigned i = 0u; i < trace.count && i < sizeof(expected) / sizeof(expected[0]); ++i)
        if (trace.targets[i] != expected[i]) ok = 0;
    if (!ok) {
        fprintf(stderr, "party default reset: flow=%u pc=$%06x children=%u DBR=$%02x S=$%04x\n",
                (unsigned)result.flow, result.pc, trace.count,
                (unsigned)cpu.data_bank, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    puts("party default reset checks: 1 passed (seven records, two services, preserved sentinels)");
    free(bus.bytes);
    return 0;
}
