#include "core/cpu_internal.h"
#include "lufia2/party.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, CAPSULE_ID = 5u, FOOD_AMOUNT = 0x154fu,
       DP_FOOD_PARTICLE_COUNT = 0x54u, PARTICLE_LIMIT = 0x20u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned spawns;
    unsigned units;
    unsigned particle_steps;
    unsigned frame_waits;
    uint8_t bad;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    Lufia2ExecutionResult result;
    switch (target) {
    case 0x82cb55u:
        if (site != 0x82cb38u || frame_size != 2u) goto bad;
        ++state->spawns;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82cbafu:
        if (site != 0x82cb3cu || frame_size != 2u) goto bad;
        result = Lufia2CapsuleApplyFoodUnit(state->memory, cpu, Child, state);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        ++state->units;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82cb8cu:
        if ((site != 0x82cb3fu && site != 0x82cb48u &&
             site != 0x82cb4bu && site != 0x82cb4eu && site != 0x82cb51u) ||
            frame_size != 2u) goto bad;
        result = Lufia2CapsuleStepFoodParticles(state->memory, cpu, Child, state);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        ++state->particle_steps;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82c492u:
        if (site != 0x82cbbdu || frame_size != 2u) goto bad;
        result = Lufia2CapsuleGetFoodMeterAddress(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x82d150u:
        if (site != 0x82cbcau || frame_size != 2u) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x868b55u:
        if (site != 0x82cba6u || frame_size != 3u) goto bad;
        ++state->frame_waits;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    case 0x829588u:
        if (site != 0x82cb29u || frame_size != 2u) goto bad;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    case 0x80953bu:
        if (site != 0x82cb31u || frame_size != 3u) goto bad;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    default:
        goto bad;
    }
bad:
    state->bad = 1u;
    return 0u;
}

static int RunCase(uint8_t amount, uint8_t starting_meter) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint32_t meter_address = 0x7e11c2u + CAPSULE_ID;
    Write(&bus, 0x7e0000u + FOOD_AMOUNT, amount);
    Write(&bus, 0x7e11a3u, CAPSULE_ID);
    Write(&bus, meter_address, starting_meter);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState child = {&memory, 0u, 0u, 0u, 0u, 0u};

    const Lufia2ExecutionResult result = Lufia2CapsuleAnimateFood(
        &memory, &cpu, Child, &child);
    const unsigned loop_count = amount == 0u ? 0u
        : ((4u * amount + 4u) < PARTICLE_LIMIT
           ? 4u * amount + 4u : PARTICLE_LIMIT);
    const unsigned applied = amount == 0u ? 0u
        : (amount < loop_count / 2u ? amount : loop_count / 2u);
    const unsigned expected_meter = starting_meter + applied > PARTICLE_LIMIT
        ? PARTICLE_LIMIT : starting_meter + applied;
    const unsigned expected_steps = amount == 0u ? 0u : loop_count + 4u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && !child.bad &&
        child.spawns == loop_count && child.units == loop_count &&
        child.particle_steps == expected_steps &&
        child.frame_waits == expected_steps * 4u &&
        Read(&bus, 0x7e0000u + FOOD_AMOUNT) == amount - applied &&
        Read(&bus, meter_address) == expected_meter &&
        Read(&bus, DP_FOOD_PARTICLE_COUNT) == 0u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x82u;
    if (!ok)
        fprintf(stderr,
            "food animation failed: amount=%u meter=%u flow=%u spawn=%u/%u unit=%u step=%u/%u waits=%u bad=%u out=$%02X/$%02X count=%u stack=$%04X\n",
            amount, starting_meter, result.flow, child.spawns, loop_count,
            child.units, child.particle_steps, expected_steps, child.frame_waits,
            child.bad, Read(&bus, 0x7e0000u + FOOD_AMOUNT), Read(&bus, meter_address),
            Read(&bus, DP_FOOD_PARTICLE_COUNT), cpu.stack);
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned cases = 0u;
    for (uint8_t amount = 0u; amount <= 10u; ++amount) {
        for (uint8_t meter = 0u; meter <= PARTICLE_LIMIT; meter += 8u) {
            if (!RunCase(amount, meter)) return 1;
            ++cases;
        }
    }
    printf("Capsule food animation pipeline: %u cases passed (amount/meter matrix, actual animator/unit/meter/particle-step routines)\n", cases);
    return 0;
}
