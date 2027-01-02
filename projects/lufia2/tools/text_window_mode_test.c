#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_scene_setup.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, UPLOAD_DP = 0x73u,
       PALETTE_SOURCE = 0xa6bfe0u, PALETTE_DEST = 0x000500u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    Bus *bus;
    uint8_t mode;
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
    ChildState *state = context;
    const unsigned i = state->calls++;
    const uint32_t expected_target = i == 0u ? 0x80c0b7u : 0x80bf0bu;
    const uint32_t expected_site = i == 0u ? 0x80bcbcu : 0x80bcdcu;
    const uint8_t expected_frame = 2u;
    if (i > 1u || target != expected_target || site != expected_site ||
        frame_size != expected_frame || cpu->program_bank != 0x80u ||
        !cpu->accumulator_is_8_bit || cpu->index_is_8_bit || cpu->direct_page ||
        cpu->decimal || cpu->stack < frame_size ||
        (i == 1u && (state->bus->bytes[WRAM + UPLOAD_DP] != 0x80u ||
                     state->bus->bytes[WRAM + WRAM_WINDOW_MODE] != state->mode))) {
        state->bad = 1u;
        return 0u;
    }
    if (i == state->fail_at) return 0u;
    if (i == 0u) cpu->accumulator = state->mode;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return 1u;
}
static int Run(uint8_t mode) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x1234u;
    cpu.accumulator_is_8_bit = 1u;
    for (unsigned i = 0u; i < 32u; ++i)
        bus.bytes[PALETTE_SOURCE + i] = (uint8_t)(0x40u + i);
    ChildState state = {&bus, mode, 0u, 0u, 99u};
    const Lufia2ExecutionResult result = Lufia2TextSetWindowMode(
        &memory, &cpu, Child, &state);
    const unsigned expected_calls = (mode & 2u) ? 2u : 1u;
    int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == LUFIA2_TEXT_COMMAND_NEXT && state.calls == expected_calls &&
        !state.bad && cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0x7eu && cpu.y == 0x1234u &&
        bus.bytes[WRAM + WRAM_WINDOW_MODE] == mode;
    if (mode & 2u) {
        okay = okay && bus.bytes[WRAM + UPLOAD_DP] == 0x80u;
        for (unsigned i = 0u; i < 32u; ++i)
            okay = okay && bus.bytes[Canonical(PALETTE_DEST + i)] == (uint8_t)(0x40u + i);
    } else {
        okay = okay && bus.bytes[WRAM + UPLOAD_DP] == 0u;
    }
    if (!okay)
        fprintf(stderr, "mode=$%02X calls=%u/%u bad=%u flow=%u pc=$%06X window=$%02X upload=$%02X Y=$%04X X=$%04X S=$%04X DB=$%02X\n",
                mode, state.calls, expected_calls, state.bad, result.flow, result.pc,
                bus.bytes[WRAM + WRAM_WINDOW_MODE], bus.bytes[WRAM + UPLOAD_DP],
                cpu.y, cpu.x, cpu.stack, cpu.data_bank);
    free(bus.bytes);
    return okay;
}

static int RunUnwind(unsigned fail_at) {
    const uint32_t expected_site = fail_at == 0u ? 0x80bcbcu : 0x80bcdcu;
    const uint16_t outstanding = fail_at == 0u ? 2u : 5u;
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x1234u;
    cpu.accumulator_is_8_bit = 1u;
    for (unsigned i = 0u; i < 32u; ++i)
        bus.bytes[PALETTE_SOURCE + i] = (uint8_t)(0x40u + i);
    ChildState state = {&bus, 0x03u, 0u, 0u, fail_at};
    const Lufia2ExecutionResult result = Lufia2TextSetWindowMode(
        &memory, &cpu, Child, &state);
    int okay = result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
        result.pc == expected_site && state.calls == fail_at + 1u && !state.bad &&
        cpu.stack == (uint16_t)(0x1ff0u - outstanding) &&
        cpu.program_bank == 0x80u &&
        cpu.data_bank == (fail_at == 0u ? 0x7eu : 0x00u) &&
        cpu.y == (fail_at == 0u ? 0x1234u : 0x0520u);
    if (fail_at == 1u) {
        okay = okay && bus.bytes[WRAM + UPLOAD_DP] == 0x80u;
        for (unsigned i = 0u; i < 32u; ++i)
            okay = okay && bus.bytes[Canonical(PALETTE_DEST + i)] == (uint8_t)(0x40u + i);
    }
    if (!okay)
        fprintf(stderr, "window unwind=%u calls=%u bad=%u flow=%u pc=$%06X stack=$%04X expected=$%04X Y=$%04X DB=$%02X\n",
                fail_at, state.calls, state.bad, result.flow, result.pc, cpu.stack,
                (uint16_t)(0x1ff0u - outstanding), cpu.y, cpu.data_bank);
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!Run(0x01u) || !Run(0x03u) || !RunUnwind(0u) || !RunUnwind(1u)) return 1;
    puts("text window mode: 4 cases passed (bit-2 dispatch; palette copy; both child unwind frames)");
    return 0;
}
