#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_scene_setup.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, ACTOR_SLOT = 0x00a7u,
       FIXTURE_SLOT = 5u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    uint8_t actor_id;
    uint8_t sprite_id;
    unsigned calls;
    unsigned bad;
    unsigned fail_at;
} ChildState;
static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address;
}
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    static const uint32_t targets[5] = {
        0x8482d5u, 0x80c0b7u, 0x80c0b7u, 0x80c01du, 0x80c1a7u
    };
    static const uint32_t sites[5] = {
        0x80bc98u, 0x80bc9eu, 0x80bca5u, 0x80bcb3u, 0x80bcb7u
    };
    static const uint8_t frames[5] = {3u, 2u, 2u, 3u, 3u};
    ChildState *state = context;
    const unsigned i = state->calls++;
    if (i >= 5u || target != targets[i] || site != sites[i] || frame_size != frames[i] ||
        cpu->program_bank != 0x80u || !cpu->accumulator_is_8_bit ||
        cpu->index_is_8_bit || cpu->direct_page || cpu->decimal ||
        cpu->stack < frame_size || (i != 0u && cpu->x != FIXTURE_SLOT)) {
        state->bad = 1u;
        return 0u;
    }
    if (i == state->fail_at) return 0u;
    if (i == 1u) cpu->accumulator = state->actor_id;
    if (i == 2u) cpu->accumulator = state->sprite_id;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return 1u;
}
static int Run(uint8_t actor_id, uint8_t sprite_id) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[WRAM + ACTOR_SLOT] = FIXTURE_SLOT;
    ChildState state = {actor_id, sprite_id, 0u, 0u, 99u};
    const Lufia2ExecutionResult result = Lufia2TextPlaceActorFromScript(
        &memory, &cpu, Child, &state);
    const uint32_t actor_address = WRAM + WRAM_ACTOR_ID + FIXTURE_SLOT;
    const uint32_t sprite_address = WRAM + WRAM_UNK_7E05D2 + FIXTURE_SLOT;
    const uint8_t expected_adjusted = (uint8_t)(actor_id - 0x4fu);
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80bcbbu &&
        state.calls == 5u && !state.bad && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.accumulator == expected_adjusted && cpu.carry == (uint8_t)(actor_id >= 0x4fu) &&
        bus.bytes[actor_address] == actor_id && bus.bytes[sprite_address] == sprite_id;
    if (!okay)
        fprintf(stderr, "actor=$%02X sprite=$%02X calls=%u bad=%u flow=%u pc=$%06X A=$%02X C=%u actorMem=$%02X spriteMem=$%02X S=$%04X\n",
                actor_id, sprite_id, state.calls, state.bad, result.flow, result.pc,
                cpu.accumulator, cpu.carry, bus.bytes[actor_address], bus.bytes[sprite_address], cpu.stack);
    free(bus.bytes);
    return okay;
}

static int RunUnwind(unsigned fail_at) {
    static const uint32_t sites[5] = {
        0x80bc98u, 0x80bc9eu, 0x80bca5u, 0x80bcb3u, 0x80bcb7u
    };
    static const uint16_t frames[5] = {3u, 2u, 2u, 3u, 3u};
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[WRAM + ACTOR_SLOT] = FIXTURE_SLOT;
    ChildState state = {0x4fu, 0x22u, 0u, 0u, fail_at};
    const Lufia2ExecutionResult result = Lufia2TextPlaceActorFromScript(
        &memory, &cpu, Child, &state);
    const int okay = result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
        result.pc == sites[fail_at] && state.calls == fail_at + 1u && !state.bad &&
        cpu.stack == (uint16_t)(0x1ff0u - frames[fail_at]) &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu;
    if (!okay)
        fprintf(stderr, "unwind=%u calls=%u bad=%u flow=%u pc=$%06X stack=$%04X expected=$%04X\n",
                fail_at, state.calls, state.bad, result.flow, result.pc, cpu.stack,
                (uint16_t)(0x1ff0u - frames[fail_at]));
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!Run(0x10u, 0x22u) || !Run(0x4eu, 0x33u) || !Run(0x4fu, 0x44u) ||
        !Run(0xffu, 0x55u))
        return 1;
    for (unsigned fail_at = 0u; fail_at < 5u; ++fail_at)
        if (!RunUnwind(fail_at)) return 1;
    puts("text scripted actor placement: 9 cases passed (five ordered children; ID/SBC boundary; all five unwind sites)");
    return 0;
}
