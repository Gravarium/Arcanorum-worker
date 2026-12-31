#include "core/cpu_internal.h"
#include "lufia2/system.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, PARTY = 0x7e0b00u, STAT_WORK = 0x7e0a1cu };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint32_t target;
    uint32_t site;
    uint16_t level_seen;
    uint8_t member_seen;
    uint8_t calls;
    uint8_t unwind;
} Trace;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    ++trace->calls;
    trace->target = target;
    trace->site = site;
    trace->level_seen = (uint16_t)(Read((void *)trace->memory->context, 0x7e09feu) |
        ((uint16_t)Read((void *)trace->memory->context, 0x7e09ffu) << 8u));
    trace->member_seen = Read((void *)trace->memory->context, 0x7e0000u + WRAM_PARTY_STAT_MEMBER_INDEX);
    if (frame_size != 3u || target != 0x81f87fu || site != 0x85cc7bu || trace->unwind)
        return 0u;
    for (unsigned stat = 0u; stat < WRAM_PARTY_BASE_STAT_WORK_COUNT; ++stat) {
        const uint16_t value = stat == 0u ? 4u : (uint16_t)(0x100u + 37u * stat);
        Write((void *)trace->memory->context, 0x7e0000u + (STAT_WORK & 0xffffu) + 2u * stat, (uint8_t)value);
        Write((void *)trace->memory->context, 0x7e0000u + (STAT_WORK & 0xffffu) + 2u * stat + 1u,
              (uint8_t)(value >> 8u));
    }
    SimulateRtlFrame(trace->memory, cpu);
    return 1u;
}

static int RunSuccess(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint16_t record_stats[WRAM_PARTY_BASE_STAT_WORK_COUNT] = {
        3u, 0x100u, 0x200u, 0x300u, 0x400u, 0x500u, 0x600u
    };
    for (unsigned i = 0u; i < WRAM_PARTY_BASE_STAT_WORK_COUNT; ++i) {
        Write(&bus, PARTY + 0x51u + 2u * i, (uint8_t)record_stats[i]);
        Write(&bus, PARTY + 0x52u + 2u * i, (uint8_t)(record_stats[i] >> 8u));
    }
    Write(&bus, PARTY + 0x0eu, 0x2au);
    Write(&bus, 0x7e0000u + WRAM_PARTY_STAT_MEMBER_INDEX, 0xffu);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = (uint16_t)PARTY;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Trace trace = {.memory = &memory};
    const Lufia2ExecutionResult result =
        Lufia2SaveDerivePartyStatBonuses(&memory, &cpu, Child, &trace);
    int okay = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85cccdu &&
        trace.calls == 1u && trace.target == 0x81f87fu && trace.site == 0x85cc7bu &&
        trace.level_seen == 0x2au && trace.member_seen == 0xffu &&
        Read(&bus, 0x7e0000u + WRAM_PARTY_STAT_MEMBER_INDEX) == 0u && cpu.stack == 0x1ff0u &&
        cpu.data_bank == 0x7eu && cpu.y == (uint16_t)PARTY && cpu.accumulator_is_8_bit;
    for (unsigned i = 0u; okay && i < WRAM_PARTY_BASE_STAT_WORK_COUNT; ++i) {
        const uint16_t child_value = i == 0u ? 4u : (uint16_t)(0x100u + 37u * i);
        const uint16_t expected = (uint16_t)(record_stats[i] - child_value);
        const uint16_t actual = (uint16_t)(Read(&bus, STAT_WORK + 2u * i) |
            ((uint16_t)Read(&bus, STAT_WORK + 2u * i + 1u) << 8u));
        okay &= actual == expected;
    }
    free(bus.bytes);
    return okay;
}

static int RunUnwind(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Write(&bus, PARTY + 0x0eu, 0x33u);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = (uint16_t)PARTY;
    cpu.accumulator_is_8_bit = 1u;
    Trace trace = {.memory = &memory, .unwind = 1u};
    const Lufia2ExecutionResult result =
        Lufia2SaveDerivePartyStatBonuses(&memory, &cpu, Child, &trace);
    const int okay = result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
        result.pc == 0x85cc7bu && trace.calls == 1u && trace.level_seen == 0x33u &&
        cpu.data_bank == 0x97u && cpu.stack != 0x1ff0u;
    free(bus.bytes);
    return okay;
}

int main(void) {
    const int success = RunSuccess();
    const int unwind = RunUnwind();
    if (!success || !unwind) {
        fprintf(stderr, "party stat bonus success=%d unwind=%d\n", success, unwind);
        return 1;
    }
    puts("party stat bonus: 2 passed (selected level, seven 16-bit child-base subtractions including wrap, member-index byte wrap, DBR/stack return, child unwind)");
    return 0;
}
