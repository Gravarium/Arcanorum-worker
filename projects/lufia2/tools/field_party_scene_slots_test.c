#include "core/cpu_internal.h"
#include "core/cpu_ops.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    unsigned prepared_count;
    uint8_t prepared_slots[5];
} Trace;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    (void)site;
    if (frame_size != 3u) return 0u;
    if (target == 0x8482d5u && trace->prepared_count < 5u) {
        trace->prepared_slots[trace->prepared_count++] =
            Read8(trace->memory, DirectAddress(cpu, 0x00a7u));
    }
    SimulateRtlFrame(trace->memory, cpu);
    return 1u;
}

static int Run(const uint8_t ids[5], unsigned expected_count) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Trace trace = {.memory = &memory};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    for (unsigned slot = 0u; slot < 6u; ++slot)
        bus.bytes[WRAM + WRAM_UNK_7E05D2 + slot] = 0xffu;
    for (unsigned slot = 0u; slot < 5u; ++slot)
        bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + slot] = ids[slot];

    const Lufia2ExecutionResult result = Lufia2FieldRebuildPartyActors(
        &memory, &cpu, Child, &trace);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x8482cfu && trace.prepared_count == expected_count;
    unsigned prepared = 0u;
    for (unsigned slot = 0u; slot < 5u; ++slot) {
        if (ids[slot] & 0x80u) continue;
        ok = ok && prepared < trace.prepared_count &&
            trace.prepared_slots[prepared] == slot &&
            bus.bytes[WRAM + WRAM_ACTOR_ID + slot] == ids[slot];
        ++prepared;
    }
    if (!ok)
        fprintf(stderr,
                "scene list count=%u expected=%u flow=%u pc=$%06X prepared=%u\n",
                expected_count, trace.prepared_count, result.flow, result.pc,
                trace.prepared_count);
    free(bus.bytes);
    return ok;
}

int main(void) {
    const uint8_t full[5] = {0u, 1u, 2u, 3u, 4u};
    const uint8_t sparse[5] = {0u, 0xffu, 2u, 0xffu, 0xffu};
    if (!Run(full, 5u) || !Run(sparse, 2u)) return 1;
    puts("field party scene slots: 2 passed (five occupied slots; sparse $FF holes)");
    return 0;
}
