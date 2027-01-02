#include "core/cpu_internal.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, ACTIVE_ACTOR = 0x7e1000u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Calls {
    const Lufia2Memory *memory;
    unsigned count;
    unsigned random_calls;
    unsigned slot_calls;
} Calls;

static uint32_t Physical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (offset < 0x2000u && (bank < 0x40u || (bank >= 0x80u && bank < 0xc0u)))
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Physical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Physical(address)] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Calls *calls = context;
    if (frame_size != 3u) return 0u;
    if (target == 0x85d9c9u && site == 0x858f90u) {
        cpu->x = 0xf60cu;
    } else if (target == 0x81b2b5u && site == 0x858fa7u) {
        const uint8_t mask = (uint8_t)cpu->accumulator;
        cpu->x = mask == 0x10u ? 0x1000u : 0u;
    } else if (target == 0x81b2dbu && site == 0x858fc4u) {
        if ((uint8_t)cpu->accumulator != 0x10u) {
            fprintf(stderr, "slot precheck target=$%06X site=$%04X frame=%u A=$%02X\n",
                    target, site & 0xffffu, frame_size, (uint8_t)cpu->accumulator);
            return 0u;
        }
        ++calls->slot_calls;
        cpu->x = 0x1000u;
    } else if (target == 0x808299u && site == 0x858fcbu) {
        if ((uint8_t)cpu->accumulator != 7u)
            return 0u;
        ++calls->random_calls;
        LoadA8(cpu, 5u); /* recovery succeeds only when the scaled result equals four */
    } else {
        return 0u;
    }
    ++calls->count;
    SimulateRtlFrame(calls->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    Calls calls = { &memory, 0u, 0u, 0u };
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[0u] = 0u;
    bus.bytes[1u] = 0x10u;
    bus.bytes[ACTIVE_ACTOR + 0x0fu] = 0x20u;

    const Lufia2ExecutionResult result = Lufia2BattleRecoverStatuses(
        &memory, &cpu, Child, &calls);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x858f89u &&
        calls.count == 24u && calls.slot_calls == 1u && calls.random_calls == 1u &&
        bus.bytes[ACTIVE_ACTOR + 0x0fu] == 0x20u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit && !cpu.decimal && !cpu.direct_page;
    if (!ok) {
        fprintf(stderr, "recovery miss flow=%u pc=$%06X calls=%u slot=%u random=%u status=$%02X\n",
                (unsigned)result.flow, result.pc, calls.count, calls.slot_calls,
                calls.random_calls, bus.bytes[ACTIVE_ACTOR + 0x0fu]);
    }
    free(bus.bytes);
    if (!ok) return 1;
    puts("battle status recovery miss: one eligible $20 status rolls bound 7; result 5 preserves status and skips later masks");
    return 0;
}
