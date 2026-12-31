#include "core/cpu_internal.h"
#include "lufia2/system.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, SRAM_BASE = 0x700000u,
       FILE_BYTES = 0x0800u, FILE_INDEX = 1u,
       FILE_BASE = SRAM_BASE + FILE_INDEX * FILE_BYTES,
       SAVE_BUFFER = 0x7e3800u, PAYLOAD_START = 4u,
       RANDOM_SEED_WORK = 0x7e0558u };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    unsigned random_calls;
    unsigned resolver_calls;
    unsigned seed_resets;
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
        if (resolved.flow != LUFIA2_EXECUTION_RETURNED) trace->malformed = 1u;
    } else if (target == 0x808299u) {
        LoadA8(cpu, RandomValue(trace->random_calls++, (uint8_t)cpu->accumulator));
        cpu->accumulator_is_8_bit = 1u;
        cpu->index_is_8_bit = 0u;
    } else if (target == 0x8082e7u) {
        ++trace->seed_resets;
    } else {
        trace->malformed = 1u;
    }
    if (frame_size == 2u) SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u) SimulateRtlFrame(trace->memory, cpu);
    else trace->malformed = 1u;
    return trace->malformed ? 0u : 1u;
}

static uint8_t DecodedByte(uint8_t encrypted, uint8_t random) {
    /* Exact source sequence: rng(); SEC; SBC byte; EOR #$FF; INC. */
    const uint8_t difference = (uint8_t)(random - encrypted);
    return (uint8_t)(difference ^ 0xffu) + 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned offset = 0u; offset < FILE_BYTES; ++offset)
        bus.bytes[FILE_BASE + offset] = (uint8_t)(offset * 29u + (offset >> 2u) + 7u);
    bus.bytes[FILE_BASE] = 0xa5u;
    bus.bytes[FILE_BASE + 1u] = 0x6du;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = FILE_INDEX;
    cpu.accumulator_is_8_bit = 1u;
    Trace trace = {.memory = &memory};
    const Lufia2ExecutionResult result = Lufia2ReadGameFile(
        &memory, &cpu, Child, NULL, &trace);
    int okay = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x809183u &&
        !trace.malformed && trace.random_calls == FILE_BYTES - PAYLOAD_START &&
        trace.resolver_calls == 1u && trace.seed_resets == 1u &&
        trace.calls == trace.random_calls + 2u &&
        bus.bytes[RANDOM_SEED_WORK] == 0x6du &&
        bus.bytes[SAVE_BUFFER] == 0xa5u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.x == FILE_BYTES && cpu.y == FILE_BYTES &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    for (unsigned offset = PAYLOAD_START; okay && offset < FILE_BYTES; ++offset) {
        const uint8_t expected = DecodedByte(bus.bytes[FILE_BASE + offset],
            RandomValue(offset - PAYLOAD_START, 0xffu));
        if (bus.bytes[SAVE_BUFFER + offset] != expected) {
            fprintf(stderr, "payload at %03x got=%02x expected=%02x encrypted=%02x\n",
                    offset, bus.bytes[SAVE_BUFFER + offset], expected,
                    bus.bytes[FILE_BASE + offset]);
            okay = 0;
        }
    }
    if (!okay) {
        fprintf(stderr, "save read flow=%u pc=%06x random=%u resolver=%u reset=%u calls=%u stack=%04x PB=%02x DB=%02x X=%04x Y=%04x seed=%02x header=%02x\n",
                (unsigned)result.flow, (unsigned)result.pc, trace.random_calls,
                trace.resolver_calls, trace.seed_resets, trace.calls,
                cpu.stack, cpu.program_bank, cpu.data_bank, cpu.x, cpu.y,
                bus.bytes[RANDOM_SEED_WORK], bus.bytes[SAVE_BUFFER]);
        fprintf(stderr, "M8=%u X8=%u\n", cpu.accumulator_is_8_bit,
                cpu.index_is_8_bit);
    }
    free(bus.bytes);
    if (!okay) return 1;
    puts("save file read checks: passed (slot resolver, seed, 2044-byte source transform, header and return state)");
    return 0;
}
