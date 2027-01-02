#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, STREAM = 0x00c3u, EFFECT_SLOT = 0x4f8fu };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static int RunValid(uint8_t target, uint8_t party_id) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = EFFECT_SLOT;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, STREAM, 0x00u); Write(&bus, STREAM + 1u, 0x90u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x7e0025u + EFFECT_SLOT, target);
    Write(&bus, 0x00153du + target, party_id);
    const uint16_t selected = (uint16_t)(0xa100u + target * 0x10u + party_id);
    const uint16_t entry = (uint16_t)(0x9000u + 2u * party_id);
    Write(&bus, 0x950000u + entry, (uint8_t)selected);
    Write(&bus, 0x950000u + entry + 1u, (uint8_t)(selected >> 8));
    const Lufia2ExecutionResult result = Lufia2BattleEffectSelectPortraitStream(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8194e9u &&
        Read(&bus, STREAM) == (uint8_t)selected && Read(&bus, STREAM + 1u) == (uint8_t)(selected >> 8) &&
        Read(&bus, STREAM + 2u) == 0x95u && cpu.accumulator_is_8_bit &&
        cpu.data_bank == 0x7eu && cpu.stack == 0x1ff0u;
    free(bus.bytes);
    return ok;
}

static int RunRejected(uint8_t target) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = EFFECT_SLOT;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, STREAM, 0x23u); Write(&bus, STREAM + 1u, 0x81u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x7e0025u + EFFECT_SLOT, target);
    const Lufia2ExecutionResult result = Lufia2BattleEffectSelectPortraitStream(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == 0x8194eau &&
        Read(&bus, STREAM) == 0x23u && Read(&bus, STREAM + 1u) == 0x81u &&
        Read(&bus, STREAM + 2u) == 0x95u && cpu.stack == 0x1ff0u;
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned valid = 0u;
    for (uint8_t target = 0u; target < 4u; ++target)
        for (uint8_t party = 0u; party < 4u; ++party)
            valid += (unsigned)RunValid(target, party);
    const int reject_four = RunRejected(4u);
    const int reject_high = RunRejected(0x80u);
    if (valid != 16u || !reject_four || !reject_high) {
        fprintf(stderr, "portrait stream selection checks: valid=%u reject4=%d reject80=%d\n",
                valid, reject_four, reject_high);
        return 1;
    }
    puts("portrait stream selection checks: 18 passed (all 4×4 target/party IDs, selector bounds)");
    return 0;
}
