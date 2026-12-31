#include "core/cpu_internal.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    FIELD_RECORDS = 0x7ff756u,
    BATTLE_SOURCE = 0x7ff8a3u,
    BATTLE_RESOURCE = 0x7ff8a4u,
    BATTLE_STYLE = 0x7ff8a0u,
    ACTION_SPECIAL_RESULT = 0x0011ddu,
    SPRITE = 0x81fbc6u,
    SIZE = 0x81fb8eu,
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

typedef struct Calls {
    const Lufia2Memory *memory;
    unsigned clear;
    unsigned sprite;
    unsigned size;
} Calls;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Calls *calls = context;
    (void)site;
    if (target == 0x85de8eu && frame_size == 3u) {
        ++calls->clear;
    } else if (target == SPRITE && frame_size == 3u) {
        ++calls->sprite;
        LoadA8(cpu, 1u);
    } else if (target == SIZE && frame_size == 3u) {
        ++calls->size;
        LoadA8(cpu, 2u);
    } else {
        return 0u;
    }
    SimulateRtlFrame(calls->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Calls calls = {&memory, 0u, 0u, 0u};
    Lufia2CpuState cpu = {0};
    bus.bytes[BATTLE_SOURCE] = 0u;
    bus.bytes[BATTLE_RESOURCE] = 0u;
    bus.bytes[BATTLE_STYLE] = 0x27u;
    bus.bytes[ACTION_SPECIAL_RESULT] = 0x77u;
    for (unsigned i = 0u; i < 6u; ++i)
        bus.bytes[FIELD_RECORDS + i] = (uint8_t)i;
    bus.bytes[FIELD_RECORDS + 6u] = 0x55u;
    cpu.program_bank = 0x81u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result = Lufia2BattleLoadEncounter(
        &memory, &cpu, Child, &calls);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x8182bcu && calls.clear == 1u &&
        calls.sprite == 6u && calls.size == 6u &&
        bus.bytes[ACTION_SPECIAL_RESULT] == 0u &&
        bus.bytes[0x11e1u] == 0x27u && bus.bytes[0x15feu] == 6u &&
        bus.bytes[0x154eu] == 6u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x81u;
    if (!ok) {
        fprintf(stderr, "field encounter result reset: flow=%u pc=$%06X clear=%u sprites=%u sizes=%u marker=$%02X counts=%u/%u stack=$%04X\n",
            result.flow, result.pc, calls.clear, calls.sprite, calls.size,
            bus.bytes[ACTION_SPECIAL_RESULT], bus.bytes[0x15feu],
            bus.bytes[0x154eu], cpu.stack);
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    puts("field encounter result reset checks: passed (field-path zeroing, six rows)");
    return 0;
}
