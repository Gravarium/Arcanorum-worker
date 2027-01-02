#include "core/child_call.h"
#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    SCRIPT_BANK = 0x90u,
    SCRIPT_CURSOR = 0x9000u,
    CONDITION_TABLE = 0x91b8b5u,
    FLAG_MASK_TABLE = 0x80be45u,
    EVENT_RECORD = 0x7ef000u,
};

typedef struct TestBus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint16_t product;
    unsigned attribute_writes;
} TestBus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint32_t targets[8];
    unsigned calls;
    unsigned updates;
    uint16_t source_x;
    uint16_t width;
    uint8_t flags;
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
    if (address == 0x004216u) return (uint8_t)bus->product;
    if (address == 0x004217u) return (uint8_t)(bus->product >> 8u);
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    address = Canonical(address);
    if (address == 0x004202u) bus->multiply_a = value;
    else if (address == 0x004203u)
        bus->product = (uint16_t)((uint16_t)bus->multiply_a * value);
    if (address >= 0x7e4000u && address < 0x7e6000u)
        ++bus->attribute_writes;
    bus->bytes[address] = value;
}

static void Put16(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[Canonical(address)] = (uint8_t)value;
    bus->bytes[Canonical(address + 1u)] = (uint8_t)(value >> 8u);
}

static uint16_t Get16(const TestBus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[Canonical(address)] |
        ((uint16_t)bus->bytes[Canonical(address + 1u)] << 8u));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    if (trace->calls < sizeof trace->targets / sizeof trace->targets[0])
        trace->targets[trace->calls] = target;
    ++trace->calls;
    if (target == 0x80e8b9u && site == 0x80d5f2u && frame_size == 2u) {
        const Lufia2ExecutionResult read = Lufia2FieldReadEventByte(
            trace->memory, cpu, NULL, NULL);
        if (read.flow != LUFIA2_EXECUTION_RETURNED) trace->bad = 1u;
        SimulateRtsFrame(trace->memory, cpu);
        return 1u;
    }
    if (target == 0x8387a3u && frame_size == 3u) {
        cpu->program_bank = 0x83u;
        const Lufia2ExecutionResult header =
            Lufia2FieldLoadObjectActionHeader(trace->memory, cpu);
        if (header.flow != LUFIA2_EXECUTION_RETURNED) {
            trace->bad = 1u;
            return 0u;
        }
        cpu->program_bank = 0x80u;
        SimulateRtlFrame(trace->memory, cpu);
        return 1u;
    }
    if (target == 0x838874u && frame_size == 3u) {
        cpu->program_bank = 0x83u;
        const Lufia2ExecutionResult header =
            Lufia2FieldLoadObjectRegionHeader(trace->memory, cpu);
        if (header.flow != LUFIA2_EXECUTION_RETURNED) {
            trace->bad = 1u;
            return 0u;
        }
        cpu->program_bank = 0x80u;
        SimulateRtlFrame(trace->memory, cpu);
        return 1u;
    }
    if ((target == 0x8ec338u || target == 0x8ec34fu) && frame_size == 3u) {
        cpu->program_bank = 0x8eu;
        const Lufia2ExecutionResult condition = target == 0x8ec338u
            ? Lufia2FieldSelectObjectCondition(trace->memory, cpu)
            : Lufia2FieldResolveObjectCondition(trace->memory, cpu);
        if (condition.flow != LUFIA2_EXECUTION_RETURNED) trace->bad = 1u;
        cpu->program_bank = 0x80u;
        SimulateRtlFrame(trace->memory, cpu);
        return 1u;
    }
    if (target == 0x80d0bau && frame_size == 2u) {
        ++trace->updates;
        trace->source_x = Get16((const TestBus *)trace->memory->context,
                                WRAM_FIELD_OBJECT_SOURCE_X);
        trace->width = Get16((const TestBus *)trace->memory->context,
                             WRAM_FIELD_OBJECT_WIDTH);
        trace->flags = Read(trace->memory->context, WRAM_FIELD_OBJECT_FLAGS);
        const Lufia2ExecutionResult update =
            Lufia2FieldUpdateEventObjectRegion(trace->memory, cpu);
        if (update.flow != LUFIA2_EXECUTION_RETURNED ||
            update.pc != 0x80d111u) {
            trace->bad = 1u;
            return 0u;
        }
        SimulateRtsFrame(trace->memory, cpu);
        return 1u;
    }
    fprintf(stderr, "unexpected chest-hit child $%06X at $%06X frame=%u\n",
            target, site, frame_size);
    trace->bad = 1u;
    return 0u;
}

static int RunCase(uint8_t extended, uint8_t set_flag, uint8_t prefix_records,
                   uint16_t expected_x, uint16_t expected_width) {
    TestBus bus = {.bytes = (uint8_t *)calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Trace trace = {&memory, {0u}, 0u, 0u, 0u, 0u, 0u, 0u};
    const uint8_t object_key = 0x0du;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_CURSOR] = object_key;
    bus.bytes[WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET] =
        (uint8_t)(prefix_records * 3u);
    bus.bytes[WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET + 1u] = 0u;
    bus.bytes[CONDITION_TABLE] = (uint8_t)(0x0du | (extended ? 0x80u : 0u));
    bus.bytes[CONDITION_TABLE + 1u] = 0x29u;
    for (unsigned bit = 0u; bit < 8u; ++bit)
        bus.bytes[FLAG_MASK_TABLE + bit] = (uint8_t)(1u << bit);
    const uint32_t flag_byte = 0x7e093bu + 5u + (extended ? 32u : 0u);
    bus.bytes[flag_byte] = set_flag ? 0x02u : 0u;
    bus.bytes[CONDITION_TABLE + 3u] = 0xffu;
    for (uint8_t record = 0u; record < prefix_records; ++record) {
        const uint32_t address = CONDITION_TABLE + (uint32_t)record * 3u +
                                 (uint32_t)prefix_records * 3u;
        bus.bytes[address] = (uint8_t)(0x30u + record);
        bus.bytes[address + 1u] = 0x11u;
        bus.bytes[address + 2u] = 0x22u;
    }
    if (prefix_records) {
        const uint32_t target = CONDITION_TABLE + (uint32_t)prefix_records * 6u;
        bus.bytes[target] = (uint8_t)(object_key | (extended ? 0x80u : 0u));
        bus.bytes[target + 1u] = 0x29u;
        bus.bytes[target + 2u] = 0x44u;
    }
    bus.bytes[EVENT_RECORD + 0x11u] = 0xa5u;
    Put16(&bus, EVENT_RECORD + 0x026u, 0x0200u);
    Put16(&bus, EVENT_RECORD + 0x004u, 0x0300u);
    bus.bytes[EVENT_RECORD + 0x200u] = object_key;
    bus.bytes[EVENT_RECORD + 0x201u] = 2u;
    bus.bytes[EVENT_RECORD + 0x202u] = 3u;
    bus.bytes[EVENT_RECORD + 0x203u] = 0x15u;
    bus.bytes[EVENT_RECORD + 0x300u] = 0x15u;
    bus.bytes[EVENT_RECORD + 0x301u] = 0xa5u;
    Put16(&bus, EVENT_RECORD + 0x302u, 0x0210u);
    Put16(&bus, EVENT_RECORD + 0x304u, 0x0101u);
    Put16(&bus, EVENT_RECORD + 0x306u, 0x0310u);
    Put16(&bus, EVENT_RECORD + 0x308u, 0x0101u);
    bus.bytes[WRAM_FIELD_PENDING_OBJECT_X] = 2u;
    bus.bytes[WRAM_FIELD_PENDING_OBJECT_Y] = 3u;
    Put16(&bus, WRAM_FIELD_SECTION_WIDTH, 32u);
    Put16(&bus, WRAM_FIELD_LAYER_CELL_BASE, 0u);
    Put16(&bus, WRAM_FIELD_METATILE_ATTRIBUTE_BASE, 0x5000u);
    bus.bytes[0x7f00c4u] = 0u;
    bus.bytes[0x7f00c5u] = 5u;
    bus.bytes[0x7f5100u] = 8u;
    bus.bytes[0x7e4062u] = 0xffu;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.x = 0x0010u;
    cpu.y = SCRIPT_CURSOR;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2FieldUpdateConditionalObjectRegion(
        &memory, &cpu, Child, &trace);
    const uint32_t expected_targets[] = {
        0x80e8b9u, 0x8387a3u, 0x838874u,
        0x8ec338u, 0x8ec34fu, 0x80d0bau
    };
    int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x80cc35u && cpu.resume_pc == 0x80cc35u &&
        trace.calls == 6u && trace.updates == 1u && !trace.bad &&
        trace.source_x == expected_x && trace.width == expected_width &&
        bus.attribute_writes != 0u &&
        trace.flags == 0xa5u && Read(&bus, WRAM_FIELD_SELECTED_OBJECT_RECORD_ID) == 13u &&
        Read(&bus, WRAM_FIELD_REGION_RECORD_ID) == 0x15u &&
        Read(&bus, WRAM_FIELD_PENDING_OBJECT_X) == 2u &&
        Read(&bus, WRAM_FIELD_PENDING_OBJECT_Y) == 3u &&
        Read(&bus, WRAM_FIELD_OBJECT_CONDITION_EXTENDED) == extended &&
        cpu.y == SCRIPT_CURSOR + 1u && cpu.stack == 0x1ff0u &&
        cpu.data_bank == SCRIPT_BANK && cpu.program_bank == 0x80u;
    for (unsigned i = 0u; i < 6u; ++i)
        ok = ok && trace.targets[i] == expected_targets[i];
    if (!ok) fprintf(stderr,
        "chest hit extended=%u set=%u prefixes=%u: flow=%u pc=$%06X calls=%u updates=%u src=$%04X width=$%04X flags=$%02X ID=%u Y=$%04X S=$%04X PB/DB=$%02X/$%02X bad=%u\n",
        extended, set_flag, prefix_records, (unsigned)result.flow, result.pc, trace.calls, trace.updates,
        trace.source_x, trace.width, trace.flags,
        Read(&bus, WRAM_FIELD_SELECTED_OBJECT_RECORD_ID), cpu.y, cpu.stack,
        cpu.program_bank, cpu.data_bank, trace.bad);
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int regular_set = RunCase(0u, 1u, 0u, 0x0210u, 0x0101u);
    const int regular_clear = RunCase(0u, 0u, 0u, 0x0310u, 0x0101u);
    const int extended_set = RunCase(1u, 1u, 0u, 0x0210u, 0x0101u);
    const int extended_clear = RunCase(1u, 0u, 0u, 0x0310u, 0x0101u);
    const int offset_hit = RunCase(0u, 1u, 2u, 0x0210u, 0x0101u);
    const int stride_hit = RunCase(1u, 0u, 2u, 0x0310u, 0x0101u);
    if (!regular_set || !regular_clear || !extended_set || !extended_clear ||
        !offset_hit || !stride_hit) return 1;
    puts("event chest matched-object service: 6 passed (ordinary/extended flag banks, coordinate pairs, offset scan, actual region update and attribute writes, child/state restore)");
    return 0;
}
