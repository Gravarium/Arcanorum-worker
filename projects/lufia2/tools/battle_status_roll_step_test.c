#include "lufia2/battle_status_roll_steps.h"
#include "lufia2/battle_action_parameter_steps.h"
#include "lufia2/system.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, ACTION_RECORD = 0x7f4400, ACTION_PTR = 0x00b8, STATUS_MASK_DP = 0x0054 };
typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint8_t multiply_high;
} Bus;
static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4217u) return bus->multiply_high;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4202u) bus->multiply_a = value;
    if ((address & 0xffffu) == 0x4203u)
        bus->multiply_high = (uint8_t)(((uint16_t)bus->multiply_a * value) >> 8);
    bus->bytes[address & 0x00ffffffu] = value;
}
static int Run(uint32_t entry, uint8_t random_value, uint8_t chance,
               uint8_t expected_mask, uint16_t expected_y, uint32_t expected_pc) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 0;
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    cpu.accumulator = random_value;
    cpu.x = 0u;
    cpu.y = (entry == 0x85d43fu) ? 0x78u : 0x7au;
    cpu.stack = 0x1ff0u;
    cpu.direct_page = 0u;
    cpu.data_bank = 0x7eu;
    cpu.program_bank = 0x85u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[ACTION_PTR] = (uint8_t)ACTION_RECORD;
    bus.bytes[ACTION_PTR + 1u] = (uint8_t)(ACTION_RECORD >> 8);
    bus.bytes[ACTION_PTR + 2u] = (uint8_t)(ACTION_RECORD >> 16);
    const uint16_t y0 = cpu.y;
    bus.bytes[ACTION_RECORD + y0] = chance;
    bus.bytes[STATUS_MASK_DP] = 1u;
    const Lufia2ExecutionResult result = Lufia2BattleStatusRollStep(&memory, &cpu, entry);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == expected_pc &&
        bus.bytes[STATUS_MASK_DP] == expected_mask && cpu.y == expected_y;
    free(bus.bytes);
    return ok;
}

static int RunFullMask(uint8_t adding) {
    enum { ACTOR = 0x7e3000u, ADDED_STATUS = 0x0a35u, REMOVED_STATUS = 0x0a36u };
    static const uint8_t samples[8] = { 0u, 25u, 50u, 75u, 99u, 100u, 42u, 80u };
    static const uint8_t chances[8] = { 1u, 25u, 51u, 75u, 100u, 99u, 43u, 79u };
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 0;
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    const uint32_t record = 0x7e4400u;
    const uint8_t old_status = adding ? 0x12u : 0xffu;
    const uint16_t initial_y = adding ? 0x78u : 0x7au;
    const uint32_t entry = adding ? 0x85d43fu : 0x85d40du;
    const uint32_t continue_pc = adding ? 0x85d43bu : 0x85d409u;
    const uint32_t finish_pc = adding ? 0x85d45au : 0x85d428u;
    uint8_t result_mask = 1u;
    uint8_t expected_roll = 0u;
    uint16_t expected_status;
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.x = 0x3000u;
    cpu.y = initial_y;
    bus.bytes[0xb8u] = (uint8_t)record;
    bus.bytes[0xb9u] = (uint8_t)(record >> 8);
    bus.bytes[0xbau] = (uint8_t)(record >> 16);
    bus.bytes[0x54u] = 1u;
    bus.bytes[ACTOR + 0x0fu] = old_status;
    bus.bytes[ACTOR + 0x10u] = 0xacu;
    for (unsigned index = 0u; index < 8u; ++index) {
        const uint16_t offset = (uint16_t)(initial_y - index * 4u);
        bus.bytes[record + offset] = chances[index];
        expected_roll = (uint8_t)((expected_roll << 1) | (samples[index] >= chances[index]));
    }
    for (unsigned index = 0u; index < 8u; ++index) {
        cpu.accumulator = samples[index];
        const Lufia2ExecutionResult result = Lufia2BattleStatusRollContinueStep(
            &memory, &cpu, entry);
        const uint32_t expected_pc = index == 7u ? finish_pc : continue_pc;
        if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != expected_pc ||
            cpu.y != (uint16_t)(initial_y - (index + 1u) * 4u)) {
            fprintf(stderr, "status mask add=%u step=%u flow=%u pc=$%06X Y=$%04X\n",
                    adding, index, (unsigned)result.flow, result.pc, cpu.y);
            free(bus.bytes);
            return 0;
        }
        result_mask = (uint8_t)((result_mask << 1) | (samples[index] >= chances[index]));
    }
    expected_status = adding ? (uint8_t)(old_status | (uint8_t)~result_mask)
                             : (uint8_t)(old_status & result_mask);
    const uint8_t observed_status = bus.bytes[ACTOR + 0x0fu];
    const uint8_t changed = (uint8_t)(old_status ^ (uint8_t)expected_status);
    const uint8_t observed_change = bus.bytes[0x7e0000u +
        (adding ? ADDED_STATUS : REMOVED_STATUS)];
    const uint8_t expected_change = adding ? (uint8_t)(expected_status ^ old_status) : changed;
    const int ok = result_mask == expected_roll && observed_status == expected_status &&
        observed_change == expected_change && bus.bytes[ACTOR + 0x10u] == 0xacu &&
        bus.bytes[0x54u] == result_mask &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu;
    if (!ok) {
        fprintf(stderr, "status mask add=%u roll=$%02X expected=$%02X status=$%04X expected-status=$%04X changed=$%02X expected-change=$%02X\n",
                adding, result_mask, expected_roll, observed_status, expected_status,
                observed_change, expected_change);
    }
    free(bus.bytes);
    return ok;
}

static int RunThresholdSweep(void) {
    enum { RECORD = 0x7e4400u };
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 0;
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    for (unsigned adding = 0u; adding < 2u; ++adding) {
        const uint16_t start_y = adding ? 0x78u : 0x7au;
        const uint32_t entry = adding ? 0x85d43fu : 0x85d40du;
        const uint32_t next_pc = adding ? 0x85d439u : 0x85d407u;
        for (unsigned sample = 0u; sample < 256u; ++sample) {
            for (unsigned chance = 0u; chance < 256u; ++chance) {
                Lufia2CpuState cpu = { 0 };
                cpu.program_bank = 0x85u;
                cpu.data_bank = 0x7eu;
                cpu.stack = 0x1ff0u;
                cpu.accumulator = (uint16_t)sample;
                cpu.accumulator_is_8_bit = 1u;
                cpu.y = start_y;
                bus.bytes[0xb8u] = (uint8_t)RECORD;
                bus.bytes[0xb9u] = (uint8_t)(RECORD >> 8);
                bus.bytes[0xbau] = (uint8_t)(RECORD >> 16);
                bus.bytes[RECORD + start_y] = (uint8_t)chance;
                bus.bytes[0x54u] = 1u;
                const Lufia2ExecutionResult result = Lufia2BattleStatusRollStep(
                    &memory, &cpu, entry);
                const uint8_t expected_mask = (uint8_t)(2u | (sample >= chance));
                if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != next_pc ||
                    bus.bytes[0x54u] != expected_mask || cpu.y != start_y - 4u ||
                    cpu.stack != 0x1ff0u) {
                    fprintf(stderr, "status threshold add=%u sample=%02X chance=%02X mask=%02X expected=%02X pc=$%06X\n",
                            adding, sample, chance, bus.bytes[0x54u], expected_mask, result.pc);
                    free(bus.bytes);
                    return 0;
                }
            }
        }
    }
    free(bus.bytes);
    return 1;
}

static int RunRandomStatusIntegration(void) {
    enum { RECORD = 0x7e4400u, RANDOM_TABLE = 0x800521u, RANDOM_INDEX = 0x800559u };
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 0;
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    for (unsigned adding = 0u; adding < 2u; ++adding) {
        const uint16_t start_y = adding ? 0x78u : 0x7au;
        const uint32_t entry = adding ? 0x85d43fu : 0x85d40du;
        const uint32_t next_pc = adding ? 0x85d439u : 0x85d407u;
        for (unsigned raw = 0u; raw < 256u; ++raw) {
            for (unsigned chance = 0u; chance <= 100u; ++chance) {
                Lufia2CpuState cpu = { 0 };
                cpu.program_bank = 0x85u;
                cpu.data_bank = 0x7eu;
                cpu.stack = 0x1ff0u;
                cpu.accumulator = 100u;
                cpu.accumulator_is_8_bit = 1u;
                cpu.index_is_8_bit = 0u;
                cpu.y = start_y;
                bus.bytes[0xb8u] = (uint8_t)RECORD;
                bus.bytes[0xb9u] = (uint8_t)(RECORD >> 8);
                bus.bytes[0xbau] = (uint8_t)(RECORD >> 16);
                bus.bytes[RECORD + start_y] = (uint8_t)chance;
                bus.bytes[0x54u] = 1u;
                bus.bytes[RANDOM_TABLE + 1u] = (uint8_t)raw;
                bus.bytes[RANDOM_INDEX] = 0u;
                Lufia2RandomScale(&memory, &cpu);
                const uint8_t sample = (uint8_t)((100u * raw) >> 8);
                const uint8_t observed_sample = (uint8_t)cpu.accumulator;
                const Lufia2ExecutionResult result = Lufia2BattleStatusRollStep(
                    &memory, &cpu, entry);
                const uint8_t expected_mask = (uint8_t)(2u | (sample >= chance));
                if (observed_sample != sample || result.flow != LUFIA2_EXECUTION_BOUNDARY ||
                    result.pc != next_pc || bus.bytes[0x54u] != expected_mask ||
                    bus.bytes[RANDOM_INDEX] != 1u || cpu.y != start_y - 4u ||
                    cpu.stack != 0x1ff0u || cpu.program_bank != 0x85u || cpu.data_bank != 0x7eu) {
                    fprintf(stderr, "random/status add=%u raw=%02X chance=%u sample=%u mask=%02X expected=%02X\n",
                            adding, raw, chance, sample, bus.bytes[0x54u], expected_mask);
                    free(bus.bytes);
                    return 0;
                }
            }
        }
    }
    free(bus.bytes);
    return 1;
}
int main(void) {
    unsigned passed = 0u;
    passed += (unsigned)Run(0x85d43fu, 50u, 51u, 2u, 0x74u, 0x85d439u);
    passed += (unsigned)Run(0x85d43fu, 51u, 51u, 3u, 0x74u, 0x85d439u);
    passed += (unsigned)Run(0x85d40du, 49u, 50u, 2u, 0x76u, 0x85d407u);
    passed += (unsigned)Run(0x85d40du, 50u, 50u, 3u, 0x76u, 0x85d407u);
    passed += (unsigned)RunFullMask(1u);
    passed += (unsigned)RunFullMask(0u);
    passed += (unsigned)RunThresholdSweep();
    passed += (unsigned)RunRandomStatusIntegration();
    if (passed != 8u) {
        fprintf(stderr, "FAIL battle status-roll checks: %u/8 passed\n", passed);
        return 1;
    }
    printf("battle status-roll checks: %u passed (boundaries, both merges, 131072 thresholds, 51712 RNG/status compositions)\n", passed);
    return 0;
}
