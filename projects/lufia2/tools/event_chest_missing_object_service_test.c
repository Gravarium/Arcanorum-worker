#include "core/child_call.h"
#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, SCRIPT_BANK = 0x90u, SCRIPT_CURSOR = 0x9000u };

typedef struct TestBus {
    uint8_t *bytes;
    uint32_t list_first;
    uint32_t list_last;
    uint32_t list_reads[8];
    unsigned list_read_count;
} TestBus;

typedef struct Trace {
    const Lufia2Memory *memory;
    unsigned reader_calls;
    unsigned missing_message_calls;
    uint8_t observed_bank;
    uint16_t observed_x;
    uint8_t bad;
} Trace;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16u);
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        (uint16_t)address < 0x2000u)
        return 0x7e0000u | (uint16_t)address;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = context;
    address = Canonical(address);
    if (address >= bus->list_first && address <= bus->list_last &&
        bus->list_read_count < sizeof bus->list_reads / sizeof bus->list_reads[0])
        bus->list_reads[bus->list_read_count++] = address;
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[Canonical(address)] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    if (target == 0x80e8b9u && site == 0x80d5f2u && frame_size == 2u) {
        const Lufia2ExecutionResult read = Lufia2FieldReadEventByte(
            trace->memory, cpu, NULL, NULL);
        if (read.flow != LUFIA2_EXECUTION_RETURNED) trace->bad = 1u;
        ++trace->reader_calls;
        SimulateRtsFrame(trace->memory, cpu);
        return 1u;
    }
    if (target == 0x858415u && site == 0x80d623u && frame_size == 3u) {
        ++trace->missing_message_calls;
        trace->observed_bank = cpu->data_bank;
        trace->observed_x = cpu->x;
        cpu->program_bank = 0x80u;
        cpu->accumulator_is_8_bit = 1u;
        cpu->index_is_8_bit = 0u;
        cpu->decimal = 0u;
        SimulateRtlFrame(trace->memory, cpu);
        return 1u;
    }
    trace->bad = 1u;
    return 0u;
}

static int RunCase(uint16_t list_offset, uint8_t preceding) {
    TestBus bus = {(uint8_t *)calloc(BUS_SIZE, 1u), 0u, 0u, {0u}, 0u};
    if (!bus.bytes) return 0;
    const uint32_t list_start = 0x91b8b5u + list_offset;
    bus.list_first = list_start;
    bus.list_last = list_start + (uint32_t)preceding * 3u;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Trace trace = {&memory, 0u, 0u, 0u, 0u, 0u};
    const uint8_t chest_key = 0x6du;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_CURSOR] = chest_key;
    bus.bytes[WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET] = (uint8_t)list_offset;
    bus.bytes[WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET + 1u] =
        (uint8_t)(list_offset >> 8u);
    for (uint8_t i = 0u; i < preceding; ++i) {
        const uint32_t address = list_start + (uint32_t)i * 3u;
        bus.bytes[address] = (uint8_t)(0x30u + i);
        bus.bytes[address + 1u] = 0u;
        bus.bytes[address + 2u] = 0u;
    }
    bus.bytes[bus.list_last] = 0xffu;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_CURSOR;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2FieldUpdateConditionalObjectRegion(
        &memory, &cpu, Child, &trace);
    int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x80cc35u && cpu.resume_pc == 0x80cc35u &&
        trace.reader_calls == 1u && trace.missing_message_calls == 1u &&
        bus.list_read_count == (unsigned)preceding + 1u &&
        !trace.bad && trace.observed_bank == 0x91u &&
        trace.observed_x == 0x8743u && cpu.y == SCRIPT_CURSOR + 1u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u &&
        cpu.data_bank == SCRIPT_BANK &&
        Read(&bus, 0x7e120au) == chest_key;
    for (uint8_t i = 0u; i <= preceding; ++i)
        ok = ok && bus.list_reads[i] == list_start + (uint32_t)i * 3u;
    if (!ok) fprintf(stderr,
        "chest miss offset=$%04X preceding=%u reads=%u: flow=%u pc=$%06X request=$%02X reader=%u message=%u DB/X=$%02X/$%04X Y=$%04X S=$%04X PB/DB=$%02X/$%02X bad=%u\n",
        list_offset, preceding, bus.list_read_count,
        (unsigned)result.flow, result.pc, Read(&bus, 0x7e120au),
        trace.reader_calls, trace.missing_message_calls,
        trace.observed_bank, trace.observed_x, cpu.y, cpu.stack,
        cpu.program_bank, cpu.data_bank, trace.bad);
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int immediate = RunCase(0u, 0u);
    const int after_records = RunCase(3u, 2u);
    if (!immediate || !after_records) return 1;
    puts("event chest missing-object service: 2 passed (immediate sentinel, nonzero-offset two-record miss, scan stride and caller restore)");
    return 0;
}
