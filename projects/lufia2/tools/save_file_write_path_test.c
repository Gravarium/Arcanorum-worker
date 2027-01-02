#include "core/cpu_internal.h"
#include "lufia2/system.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, SRAM_BASE = 0x700000u, SRAM_SIZE = 0x2000u,
       FILE_BYTES = 0x0800u, FILE_INDEX = 2u,
       FILE_BASE = SRAM_BASE + FILE_INDEX * FILE_BYTES,
       SAVE_BUFFER = 0x7e3800u, PAYLOAD_START = 4u,
       RANDOM_SEED_WORK = 0x7e0558u };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    unsigned random_calls;
    unsigned resolver_calls;
    unsigned seed_resets;
    unsigned checksum_calls;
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

static uint8_t RandomValue(unsigned draw, uint8_t bound) {
    if (bound == 0u) return 0u;
    return (uint8_t)((draw * 37u + 11u) % bound);
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    (void)site;
    ++trace->calls;
    if (target == 0x8091d3u) {
        ++trace->resolver_calls;
        const Lufia2ExecutionResult resolved =
            Lufia2ResolveSaveFileAddress(trace->memory, cpu);
        if (resolved.flow != LUFIA2_EXECUTION_RETURNED) {
            trace->malformed = 1u;
            return 0u;
        }
    } else if (target == 0x808299u) {
        const uint8_t bound = (uint8_t)cpu->accumulator;
        LoadA8(cpu, RandomValue(trace->random_calls++, bound));
        cpu->accumulator_is_8_bit = 1u;
        cpu->index_is_8_bit = 0u;
    } else if (target == 0x8082e7u) {
        ++trace->seed_resets;
    } else if (target == 0x8090fcu) {
        ++trace->checksum_calls;
        const Lufia2ExecutionResult checksum =
            Lufia2SaveFileChecksum(trace->memory, cpu, Child, trace);
        if (checksum.flow != LUFIA2_EXECUTION_RETURNED) {
            trace->malformed = 1u;
            return 0u;
        }
    } else {
        trace->malformed = 1u;
        return 0u;
    }
    if (frame_size == 2u)
        SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u)
        SimulateRtlFrame(trace->memory, cpu);
    else {
        trace->malformed = 1u;
        return 0u;
    }
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.bytes[SRAM_BASE] = 0x0bu;
    for (unsigned slot = 0u; slot < SRAM_SIZE; ++slot)
        bus.bytes[SRAM_BASE + slot] = (uint8_t)(slot * 13u + 0x29u);
    bus.bytes[SRAM_BASE] = 0x0bu;
    for (unsigned offset = 0u; offset < FILE_BYTES; ++offset)
        bus.bytes[SAVE_BUFFER + offset] = (uint8_t)(offset * 17u + (offset >> 3u));
    const uint8_t original_header = bus.bytes[SRAM_BASE];

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = FILE_INDEX;
    cpu.x = 0x1234u;
    cpu.y = 0x5678u;
    cpu.accumulator_is_8_bit = 1u;
    Trace trace = {.memory = &memory};

    const Lufia2ExecutionResult result =
        Lufia2WriteGameFile(&memory, &cpu, Child, &trace);
    const uint16_t routine_checksum = (uint16_t)(bus.bytes[0x000056u] |
        ((uint16_t)bus.bytes[0x000057u] << 8u));
    const unsigned expected_random = 1u + FILE_BYTES - PAYLOAD_START;
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8091d2u &&
        !trace.malformed && trace.random_calls == expected_random &&
        trace.resolver_calls == 2u && trace.seed_resets == 1u &&
        trace.checksum_calls == 1u && trace.calls == expected_random + 4u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0x7eu && cpu.x == FILE_INDEX * FILE_BYTES && cpu.y == 0u &&
        (uint8_t)cpu.accumulator == (original_header & 0x0fu) &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit &&
        bus.bytes[FILE_BASE] == (original_header & 0x0fu) &&
        bus.bytes[FILE_BASE + 1u] == RandomValue(0u, 0x70u) &&
        bus.bytes[FILE_BASE + 2u] == (uint8_t)routine_checksum &&
        bus.bytes[FILE_BASE + 3u] == (uint8_t)(routine_checksum >> 8u) &&
        bus.bytes[RANDOM_SEED_WORK] == RandomValue(0u, 0x70u);
    for (unsigned offset = PAYLOAD_START; ok && offset < FILE_BYTES; ++offset) {
        const unsigned draw = 1u + offset - PAYLOAD_START;
        const uint8_t expected = (uint8_t)(bus.bytes[SAVE_BUFFER + offset] +
                                           RandomValue(draw, 0xffu));
        if (bus.bytes[FILE_BASE + offset] != expected) {
            fprintf(stderr, "payload mismatch at %03x: got=%02x expected=%02x source=%02x draw=%u random=%02x\n",
                    offset, bus.bytes[FILE_BASE + offset], expected,
                    bus.bytes[SAVE_BUFFER + offset], draw,
                    RandomValue(draw, 0xffu));
            ok = 0;
        }
    }
    if (!ok) {
        fprintf(stderr, "save file write flow=%u pc=%06x random=%u resolvers=%u resets=%u checksum=%u calls=%u header=%02x seed=%02x checksum=%04x expected=%04x stack=%04x PB=%02x DB=%02x\n",
                (unsigned)result.flow, (unsigned)result.pc, trace.random_calls,
                trace.resolver_calls, trace.seed_resets, trace.checksum_calls,
                trace.calls, bus.bytes[FILE_BASE], bus.bytes[FILE_BASE + 1u],
                (unsigned)(bus.bytes[FILE_BASE + 2u] |
                           ((uint16_t)bus.bytes[FILE_BASE + 3u] << 8u)),
                routine_checksum, cpu.stack, cpu.program_bank, cpu.data_bank);
    }
    free(bus.bytes);
    if (!ok) return 1;
    printf("save file write checks: passed (%u random draws, %u-byte encrypted payload, source-checksum field/header/seed and caller stack/bank return state)\n",
           trace.random_calls, FILE_BYTES - PAYLOAD_START);
    return 0;
}
