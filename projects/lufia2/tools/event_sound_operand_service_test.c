#include "core/child_call.h"
#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24 };

typedef struct TestBus {
    uint8_t *bytes;
} TestBus;

typedef struct ChildTrace {
    const Lufia2Memory *memory;
    unsigned reads;
    unsigned sound_entries;
    uint8_t observed_operand;
    uint8_t bad;
} ChildTrace;

static uint8_t Read(void *context, uint32_t address) {
    const TestBus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildTrace *trace = context;
    if (target == 0x80e8b9u && site == 0x80d2bbu && frame_size == 2u) {
        const Lufia2ExecutionResult read = Lufia2FieldReadEventByte(
            trace->memory, cpu, NULL, NULL);
        if (read.flow != LUFIA2_EXECUTION_RETURNED) trace->bad = 1u;
        ++trace->reads;
        SimulateRtsFrame(trace->memory, cpu);
        return 1u;
    }
    if (target == 0x848775u && site == 0x80d2beu && frame_size == 3u) {
        ++trace->sound_entries;
        trace->observed_operand = (uint8_t)cpu->accumulator;
        cpu->program_bank = 0x80u;
        SimulateRtlFrame(trace->memory, cpu);
        return 1u;
    }
    trace->bad = 1u;
    return 0u;
}

static int RunCase(TestBus *bus, const Lufia2Memory *memory,
                   uint16_t cursor, uint8_t script_bank, uint8_t operand) {
    memset(bus->bytes, 0, BUS_SIZE);
    Lufia2CpuState cpu = {0};
    ChildTrace trace = {memory, 0u, 0u, 0u, 0u};
    const uint32_t script_address = ((uint32_t)script_bank << 16) | cursor;
    bus->bytes[script_address] = operand;
    bus->bytes[WRAM_FIELD_EVENT_RUNNING_BANK] = script_bank;
    bus->bytes[0x7e0000u | WRAM_FIELD_MAP_FLAGS] = 0x02u;
    cpu.program_bank = 0x80u;
    cpu.data_bank = script_bank;
    cpu.stack = 0x1ff0u;
    cpu.y = cursor;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result = Lufia2FieldSendEventSound(
        memory, &cpu, Child, &trace);
    const uint16_t expected_cursor = cursor == 0xffffu ? 0x8000u :
        (uint16_t)(cursor + 1u);
    const uint8_t expected_bank = cursor == 0xffffu ?
        (uint8_t)(script_bank + 1u) : script_bank;
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x80cc35u && cpu.resume_pc == 0x80cc35u &&
        trace.reads == 1u && trace.sound_entries == 1u && !trace.bad &&
        trace.observed_operand == operand && cpu.y == expected_cursor &&
        cpu.data_bank == expected_bank &&
        bus->bytes[WRAM_FIELD_EVENT_RUNNING_BANK] == expected_bank &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u;
    if (!ok) fprintf(stderr,
        "sound operand cursor $%02X:%04X: flow=%u pc=$%06X operand=$%02X Y=$%04X DB=$%02X bank=$%02X S=$%04X reads=%u sound=%u bad=%u\n",
        script_bank, cursor, (unsigned)result.flow, result.pc,
        trace.observed_operand, cpu.y, cpu.data_bank,
        bus->bytes[WRAM_FIELD_EVENT_RUNNING_BANK], cpu.stack,
        trace.reads, trace.sound_entries, trace.bad);
    return ok;
}

int main(void) {
    TestBus bus = {(uint8_t *)calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int normal = RunCase(&bus, &memory, 0x9234u, 0x85u, 0x63u);
    const int rollover = RunCase(&bus, &memory, 0xffffu, 0x85u, 0x4au);
    free(bus.bytes);
    if (!normal || !rollover) return 1;
    puts("event sound operand service checks: 2 passed (operand forwarding, bank-window rollover)");
    return 0;
}
