#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    EFFECT_ID = 0x971262u,
    TARGET_COUNT = 0x7e4f0au,
    FRAME_MARKER = 0x0012f3u,
    POPUPS = 0x81c35fu,
    EFFECT = 0x81895eu,
    SPRITES = 0x858a2fu,
    FRAME_INPUT = 0x85ec81u,
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

typedef struct Calls {
    unsigned popups;
    unsigned effects;
    unsigned sprites;
    unsigned frames;
    uint8_t popup_args[2];
    uint8_t effect_args[2];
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
    if (frame_size != 3u)
        return 0u;
    if (target == POPUPS) {
        if (calls->popups < 2u)
            calls->popup_args[calls->popups] = (uint8_t)cpu->accumulator;
        ++calls->popups;
    } else if (target == EFFECT) {
        if (calls->effects < 2u)
            calls->effect_args[calls->effects] = (uint8_t)cpu->accumulator;
        ++calls->effects;
    } else if (target == SPRITES) {
        ++calls->sprites;
    } else if (target == FRAME_INPUT) {
        ++calls->frames;
    } else {
        return 0u;
    }
    cpu->stack = (uint16_t)(cpu->stack + 3u);
    return 1u;
}

static int RunCase(Bus *bus, const Lufia2Memory *memory, uint8_t effect_id,
                   uint8_t target_count, int expect_pause) {
    Calls calls = {0u, 0u, 0u, 0u, {0u, 0u}, {0u, 0u}};
    Lufia2CpuState cpu = {0};
    bus->bytes[EFFECT_ID] = effect_id;
    bus->bytes[TARGET_COUNT] = target_count;
    bus->bytes[FRAME_MARKER] = 0u;
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result = Lufia2BattleRunActionEffects(
        memory, &cpu, Child, &calls);
    const unsigned expected_sprites = expect_pause ? 60u : 0u;
    const unsigned expected_frames = expect_pause ? 60u : 0u;
    const unsigned expected_effects = (target_count ? 1u : 0u) +
        (expect_pause ? 0u : 1u);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81b173u && calls.popups == 2u &&
        calls.popup_args[0] == 1u && calls.popup_args[1] == 3u &&
        calls.effects == expected_effects &&
        calls.sprites == expected_sprites && calls.frames == expected_frames &&
        (!target_count || calls.effect_args[0] == 0x9au) &&
        (expect_pause || calls.effect_args[target_count ? 1u : 0u] == effect_id) &&
        bus->bytes[FRAME_MARKER] == (expect_pause ? 0xffu : 0u) &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x97u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit == 1u &&
        cpu.index_is_8_bit == 0u && cpu.direct_page == 0u;
    if (!ok)
        fprintf(stderr, "FAIL effect=$%02X targets=%u pause=%d result=%u/$%06X popups=%u effects=%u sprites=%u frames=%u stack=$%04X\n",
            effect_id, target_count, expect_pause, result.flow, result.pc, calls.popups,
            calls.effects, calls.sprites, calls.frames, cpu.stack);
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    checks += (unsigned)RunCase(&bus, &memory, 0xffu, 0u, 1);
    checks += (unsigned)RunCase(&bus, &memory, 0x72u, 0u, 0);
    checks += (unsigned)RunCase(&bus, &memory, 0xffu, 2u, 1);
    checks += (unsigned)RunCase(&bus, &memory, 0x72u, 2u, 0);
    for (unsigned target_count = 0u; target_count < 256u; ++target_count)
        checks += (unsigned)RunCase(&bus, &memory, 0x72u,
                                    (uint8_t)target_count, 0);
    free(bus.bytes);
    if (checks != 260u) {
        fprintf(stderr, "Capsule action-effect checks: %u/260 passed\n", checks);
        return 1;
    }
    puts("Capsule action-effect checks: 260 passed (all target-count bytes plus FF pause and ordinary effect branches)");
    return 0;
}

