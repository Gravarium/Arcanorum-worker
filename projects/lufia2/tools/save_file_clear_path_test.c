#include "core/cpu_internal.h"
#include "lufia2/system.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, SRAM_BASE = 0x700000u,
       FILE_BYTES = 0x0800u, FILE_INDEX = 3u,
       FILE_BASE = SRAM_BASE + FILE_INDEX * FILE_BYTES,
       SAVE_BUFFER = 0x7e3800u };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    unsigned resolver_calls;
    unsigned writer_calls;
    uint8_t bad_slot;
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
    if (target == 0x8091d3u) {
        ++trace->resolver_calls;
        if ((uint8_t)cpu->accumulator != FILE_INDEX) trace->bad_slot = 1u;
        const Lufia2ExecutionResult resolved =
            Lufia2ResolveSaveFileAddress(trace->memory, cpu);
        if (resolved.flow != LUFIA2_EXECUTION_RETURNED) trace->malformed = 1u;
    } else if (target == 0x809184u) {
        ++trace->writer_calls;
        if ((uint8_t)cpu->accumulator != FILE_INDEX) trace->bad_slot = 1u;
    } else trace->malformed = 1u;
    if (frame_size == 2u) SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u) SimulateRtlFrame(trace->memory, cpu);
    else trace->malformed = 1u;
    return trace->malformed ? 0u : 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned offset = 0u; offset < 0x2000u; ++offset)
        bus.bytes[SRAM_BASE + offset] = (uint8_t)(offset * 23u + 9u);
    for (unsigned offset = 0u; offset < FILE_BYTES; ++offset)
        bus.bytes[SAVE_BUFFER + offset] = (uint8_t)(offset * 19u + 5u);
    const uint8_t other_header = bus.bytes[SRAM_BASE + FILE_BYTES];

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = FILE_INDEX;
    cpu.accumulator_is_8_bit = 1u;
    Trace trace = {.memory = &memory};
    const Lufia2ExecutionResult result =
        Lufia2ClearGameFile(&memory, &cpu, Child, &trace);
    int okay = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80914au &&
        !trace.malformed && !trace.bad_slot && trace.resolver_calls == 2u &&
        trace.writer_calls == 1u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        bus.bytes[FILE_BASE] == 0xf0u &&
        bus.bytes[SRAM_BASE + FILE_BYTES] == other_header;
    for (unsigned offset = 0u; okay && offset < FILE_BYTES; ++offset) {
        if (bus.bytes[SAVE_BUFFER + offset] != (uint8_t)(offset * 19u + 5u) ||
            bus.bytes[0x7e5000u + offset] != 0u)
            okay = 0;
    }
    if (!okay) {
        fprintf(stderr, "clear flow=%u pc=%06x resolve=%u writer=%u malformed=%u slot=%u header=%02x stack=%04x\n",
                (unsigned)result.flow, (unsigned)result.pc, trace.resolver_calls,
                trace.writer_calls, trace.malformed, trace.bad_slot,
                bus.bytes[FILE_BASE], cpu.stack);
        fprintf(stderr, "neighbor=%02x expected=%02x PB=%02x DB=%02x buffer0=%02x A=%04x X=%04x Y=%04x\n",
                bus.bytes[SRAM_BASE + FILE_BYTES], other_header,
                cpu.program_bank, cpu.data_bank, bus.bytes[SAVE_BUFFER],
                cpu.accumulator, cpu.x, cpu.y);
    }
    free(bus.bytes);
    if (!okay) return 1;
    puts("save-file clear checks: passed (source X-indexed clear span, selected-slot header, neighboring slot and return state)");
    return 0;
}
