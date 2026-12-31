#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, INVALID_SLOTS = (1u << 3u) | (1u << 1u) };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint8_t indices[8];
    uint8_t clear_flags[8];
    unsigned calls;
    uint8_t malformed;
} Trace;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    (void)site;
    if (trace->calls >= 8u) trace->malformed = 1u;
    else {
        const unsigned call = trace->calls++;
        trace->indices[call] = (uint8_t)cpu->accumulator;
        if (target == 0x8090e5u) {
            trace->clear_flags[call] = 0u;
            cpu->carry = ((INVALID_SLOTS >> (uint8_t)cpu->accumulator) & 1u);
        } else if (target == 0x80911cu) {
            trace->clear_flags[call] = 1u;
            cpu->carry = 0u;
        } else trace->malformed = 1u;
    }
    if (frame_size == 2u) SimulateRtsFrame(trace->memory, cpu);
    else trace->malformed = 1u;
    return trace->malformed ? 0u : 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0x4a31u;
    cpu.x = 0x1234u;
    cpu.y = 0x5678u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    Trace trace = {.memory = &memory};
    const Lufia2ExecutionResult result =
        Lufia2ValidateSaveFiles(&memory, &cpu, Child, &trace);
    static const uint8_t expected_indices[] = {3u, 3u, 2u, 1u, 1u, 0u};
    static const uint8_t expected_clear[] = {0u, 1u, 0u, 0u, 1u, 0u};
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80905eu && !trace.malformed && trace.calls == 6u &&
        bus.bytes[0x000066u] == 0x0au && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.accumulator == 0x4a31u && cpu.x == 0x0034u && cpu.y == 0x0078u &&
        cpu.accumulator_is_8_bit && cpu.index_is_8_bit;
    int matches = okay;
    for (unsigned i = 0u; matches && i < 6u; ++i)
        if (trace.indices[i] != expected_indices[i] ||
            trace.clear_flags[i] != expected_clear[i]) matches = 0;
    if (!matches)
        fprintf(stderr, "validation flow=%u pc=%06x calls=%u invalid=%02x malformed=%u stack=%04x PB=%02x DB=%02x\n",
                (unsigned)result.flow, (unsigned)result.pc, trace.calls,
                bus.bytes[0x000066u], trace.malformed, cpu.stack,
                cpu.program_bank, cpu.data_bank);
    if (!matches)
        fprintf(stderr, "A=%04x X=%04x Y=%04x M8=%u X8=%u\n", cpu.accumulator,
                cpu.x, cpu.y, cpu.accumulator_is_8_bit, cpu.index_is_8_bit);
    free(bus.bytes);
    if (!matches) return 1;
    puts("save validation checks: passed (slots 3→0, invalid slot clears, mask rotation and caller state)");
    return 0;
}
