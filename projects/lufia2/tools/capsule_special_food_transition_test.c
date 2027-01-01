#include "core/cpu_internal.h"
#include "lufia2/party.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, CAPSULE_ID = 3u, ITEM_ID = 0x123u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    unsigned consumes;
    unsigned fail_messages;
    uint8_t reverting;
    uint8_t bad;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    static const uint32_t success_targets[] = {
        0x82c482u, 0x82c482u, 0x82fad0u, 0x80953bu, 0x829353u,
        0x8093feu, 0x829353u, 0x82c818u, 0x829353u, 0x8093feu
    };
    static const uint32_t success_sites[] = {
        0x82cc6du, 0x82cc90u, 0x82cccdu, 0x82ccd4u, 0x82ccdau,
        0x82ccdfu, 0x82cce5u, 0x82cce8u, 0x82ccedu, 0x82ccf3u
    };
    static const uint32_t failure_targets[] = {0x82c482u, 0x8297e3u};
    static const uint32_t failure_sites[] = {0x82cc6du, 0x82ccfau};
    const int failed_match = state->fail_messages != 0u;
    const unsigned index = state->calls;
    const unsigned limit = failed_match ? 2u : 10u;
    const uint32_t *targets = failed_match ? failure_targets : success_targets;
    const uint32_t *sites = failed_match ? failure_sites : success_sites;
    if (index >= limit || frame_size != (targets[index] == 0x80953bu ||
        targets[index] == 0x8093feu ? 3u : 2u) || target != targets[index] ||
        site != (state->reverting && index == 1u ? 0x82ccb1u : sites[index])) {
        fprintf(stderr, "child mismatch i=%u target=$%06X/$%06X site=$%06X/$%06X frame=%u\n",
            index, target, index < limit ? targets[index] : 0u, site,
            index < limit ? (state->reverting && index == 1u ? 0x82ccb1u : sites[index]) : 0u,
            frame_size);
        state->bad = 1u;
        return 0u;
    }
    ++state->calls;
    if (target == 0x82c482u) {
        const Lufia2ExecutionResult result = Lufia2CapsuleGetStatusAddress(
            state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) state->bad = 1u;
    } else if (target == 0x82fad0u) {
        if (cpu->accumulator != 1u || cpu->x != 4u) state->bad = 1u;
        ++state->consumes;
    }
    if (frame_size == 3u)
        SimulateRtlFrame(state->memory, cpu);
    else
        SimulateRtsFrame(state->memory, cpu);
    return state->bad ? 0u : 1u;
}

static int RunCase(uint8_t reverting, uint8_t matches) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint8_t initial_state = reverting ? 0x0du : 1u;
    const uint8_t selected_form = 2u;
    const uint8_t reversion_form = 3u;
    const uint8_t expected_state = matches
        ? (reverting ? 5u : 9u) : initial_state;
    const uint8_t expected_form = matches
        ? (reverting ? reversion_form : 5u) : selected_form;
    Write(&bus, 0x7e11a3u, CAPSULE_ID);
    Write(&bus, 0x7e11a4u, selected_form);
    Write(&bus, 0x7e11beu, initial_state);
    Write16(&bus, 0x7e0a06u, ITEM_ID);
    Write(&bus, 0x7e14afu, 4u);
    Write16(&bus, 0x8ee49au + 2u * CAPSULE_ID,
            !reverting && matches ? ITEM_ID : 0x222u);
    Write16(&bus, 0x8ee4a8u + 2u * CAPSULE_ID,
            reverting && matches ? ITEM_ID : 0x222u);
    Write(&bus, 0x8ee4b6u + 2u * CAPSULE_ID,
          reverting ? reversion_form : selected_form);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState child = {&memory, 0u, 0u, (uint8_t)!matches, reverting, 0u};
    const Lufia2ExecutionResult result = Lufia2CapsuleApplySpecialFood(
        &memory, &cpu, Child, &child);
    const unsigned expected_calls = matches ? 10u : 2u;
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && !child.bad &&
        child.calls == expected_calls && child.consumes == (matches ? 1u : 0u) &&
        Read(&bus, 0x7e11beu) == expected_state &&
        Read(&bus, 0x7e11a4u) == expected_form &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x82u;
    if (!ok)
        fprintf(stderr, "special-food transition failed: reverting=%u matches=%u flow=%u calls=%u consume=%u state=$%02X form=%u item=$%04X evo=$%04X rev=$%04X formtbl=%u saved=%u x=%04X db=%02X bad=%u\n",
            reverting, matches, result.flow, child.calls, child.consumes,
            Read(&bus, 0x7e11beu), Read(&bus, 0x7e11a4u),
            (unsigned)(Read(&bus, 0x7e0a06u) | (Read(&bus, 0x7e0a07u) << 8)),
            (unsigned)(Read(&bus, 0x8ee4a0u) | (Read(&bus, 0x8ee4a1u) << 8)),
            (unsigned)(Read(&bus, 0x8ee4aeu) | (Read(&bus, 0x8ee4afu) << 8)),
            Read(&bus, 0x8ee4bcu), Read(&bus, 0u), cpu.x, cpu.data_bank, child.bad);
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!RunCase(0u, 1u) || !RunCase(1u, 1u) || !RunCase(0u, 0u)) return 1;
    puts("Capsule special-food transitions: 3 cases passed (evolution, reversion, mismatch/no consumption)");
    return 0;
}
