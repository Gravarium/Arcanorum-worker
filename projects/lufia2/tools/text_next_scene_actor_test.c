#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_scene_setup.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, RELOAD_FLAGS = 0x05b3u,
       ACTOR_SLOT_DP = 0x00a7u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    unsigned calls;
    unsigned expected_calls;
    uint8_t reload_branch;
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
    ChildState *state = context;
    const unsigned i = state->calls++;
    const uint32_t expected_site = state->reload_branch ?
        (i == 0u ? 0x80bc4cu : 0x80bc4fu) : 0x80bc44u;
    const uint32_t expected_target = state->reload_branch ? 0x80c0b7u : 0x80bc98u;
    if (i >= state->expected_calls || site != expected_site ||
        target != expected_target || frame_size != 2u ||
        cpu->program_bank != 0x80u || !cpu->accumulator_is_8_bit ||
        cpu->index_is_8_bit || cpu->direct_page || cpu->decimal ||
        cpu->stack < frame_size) {
        state->bad = 1u;
        return 0u;
    }
    if (i == state->fail_at) return 0u;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return 1u;
}

static int Run(uint8_t reload, uint8_t initial_slot, unsigned expected_calls,
               uint8_t final_slot) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[WRAM + RELOAD_FLAGS] = reload;
    bus.bytes[WRAM + ACTOR_SLOT_DP] = initial_slot;
    ChildState state = {0u, expected_calls, (uint8_t)((reload & 0x10u) != 0u), 0u, 99u};
    const Lufia2ExecutionResult result = Lufia2TextPlaceNextSceneActor(
        &memory, &cpu, Child, &state);
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == LUFIA2_TEXT_COMMAND_NEXT && state.calls == expected_calls &&
        !state.bad && cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0x7eu && bus.bytes[WRAM + ACTOR_SLOT_DP] == final_slot;
    if (!okay)
        fprintf(stderr, "reload=$%02X calls=%u/%u bad=%u flow=%u pc=$%06X slot=$%02X expected=$%02X stack=$%04X\n",
                reload, state.calls, expected_calls, state.bad, result.flow,
                result.pc, bus.bytes[WRAM + ACTOR_SLOT_DP], final_slot, cpu.stack);
    free(bus.bytes);
    return okay;
}


static int RunUnwind(uint8_t reload, unsigned fail_at) {
    const uint32_t expected_site = reload ?
        (fail_at == 0u ? 0x80bc4cu : 0x80bc4fu) : 0x80bc44u;
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[WRAM + RELOAD_FLAGS] = reload ? 0x10u : 0u;
    bus.bytes[WRAM + ACTOR_SLOT_DP] = 7u;
    ChildState state = {0u, reload ? 2u : 1u, reload, 0u, fail_at};
    const Lufia2ExecutionResult result = Lufia2TextPlaceNextSceneActor(
        &memory, &cpu, Child, &state);
    const int okay = result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
        result.pc == expected_site && state.calls == fail_at + 1u && !state.bad &&
        cpu.stack == 0x1feeu && cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        bus.bytes[WRAM + ACTOR_SLOT_DP] == 7u;
    if (!okay)
        fprintf(stderr, "reload=$%02X unwind=%u calls=%u bad=%u flow=%u pc=$%06X stack=$%04X slot=$%02X\n",
                reload, fail_at, state.calls, state.bad, result.flow, result.pc,
                cpu.stack, bus.bytes[WRAM + ACTOR_SLOT_DP]);
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!Run(0x00u, 7u, 1u, 8u) || !Run(0x10u, 7u, 2u, 7u) ||
        !RunUnwind(0u, 0u) || !RunUnwind(0x10u, 0u) || !RunUnwind(0x10u, 1u))
        return 1;
    puts("text next scene actor: 5 cases passed (both reload branches; three child unwind sites)");
    return 0;
}
