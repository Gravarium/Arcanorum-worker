#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, EFFECT_POOL = 0x7e0000u, STREAM = 0x00c3u };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void Init(Lufia2CpuState *cpu, uint16_t slot) {
    cpu->program_bank = 0x81u;
    cpu->data_bank = 0x97u;
    cpu->stack = 0x1ff0u;
    cpu->y = slot;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
}

static int RunJump(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    Init(&cpu, 0x4f8fu);
    Write(&bus, STREAM, 0x23u); Write(&bus, STREAM + 1u, 0x81u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x958123u, 0xbcu); Write(&bus, 0x958124u, 0x9au);
    const Lufia2ExecutionResult result = Lufia2BattleEffectJump(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x819197u &&
        Read(&bus, STREAM) == 0xbcu && Read(&bus, STREAM + 1u) == 0x9au &&
        Read(&bus, STREAM + 2u) == 0x95u && cpu.accumulator_is_8_bit && cpu.data_bank == 0x97u;
    free(bus.bytes);
    return ok;
}

static int RunCountedLoop(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    const uint16_t slot = 0x4f8fu;
    Init(&cpu, slot);
    Write(&bus, STREAM, 0x23u); Write(&bus, STREAM + 1u, 0x81u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x958123u, 0x02u);
    const Lufia2ExecutionResult begin = Lufia2BattleEffectLoopStart(&memory, &cpu);
    const int began = begin.flow == LUFIA2_EXECUTION_RETURNED && begin.pc == 0x8194ffu &&
        Read(&bus, STREAM) == 0x24u && Read(&bus, STREAM + 1u) == 0x81u &&
        Read(&bus, EFFECT_POOL + slot + 7u) == 0x02u &&
        Read(&bus, EFFECT_POOL + slot + 8u) == 0x24u &&
        Read(&bus, EFFECT_POOL + slot + 9u) == 0x81u;
    if (!began) fprintf(stderr, "repeat-start pc=$%06X result=%u cursor=$%02X%02X count=$%02X target=$%02X%02X DBR=$%02X\n", begin.pc, begin.flow, Read(&bus, STREAM + 1u), Read(&bus, STREAM), Read(&bus, EFFECT_POOL + slot + 7u), Read(&bus, EFFECT_POOL + slot + 9u), Read(&bus, EFFECT_POOL + slot + 8u), cpu.data_bank);
    const Lufia2ExecutionResult loop = Lufia2BattleEffectRepeat(&memory, &cpu);
    const int repeated = loop.flow == LUFIA2_EXECUTION_RETURNED && loop.pc == 0x819552u &&
        Read(&bus, EFFECT_POOL + slot + 7u) == 0x01u &&
        Read(&bus, STREAM) == 0x24u && Read(&bus, STREAM + 1u) == 0x81u &&
        cpu.data_bank == 0x7eu;
    if (!began || !repeated)
        fprintf(stderr, "counted loop begin=%d repeat=%d count=$%02X cursor=$%02X%02X\n",
                began, repeated, Read(&bus, EFFECT_POOL + slot + 7u),
                Read(&bus, STREAM + 1u), Read(&bus, STREAM));
    free(bus.bytes);
    return began && repeated;
}

typedef Lufia2ExecutionResult (*EffectFlowCall)(
    const Lufia2Memory *, Lufia2CpuState *);

static int RunCountedLevel(EffectFlowCall start, EffectFlowCall next,
                           uint16_t level_offset, uint32_t start_pc,
                           uint32_t next_pc) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    const uint16_t slot = 0x4f8fu;
    Init(&cpu, slot);
    Write(&bus, STREAM, 0x23u); Write(&bus, STREAM + 1u, 0x81u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x958123u, 0x03u);
    const uint32_t counter = EFFECT_POOL + slot + level_offset;
    const Lufia2ExecutionResult began = start(&memory, &cpu);
    const int start_ok = began.flow == LUFIA2_EXECUTION_RETURNED && began.pc == start_pc &&
        Read(&bus, counter) == 0x03u && Read(&bus, counter + 1u) == 0x24u &&
        Read(&bus, counter + 2u) == 0x81u && Read(&bus, STREAM) == 0x24u;
    const Lufia2ExecutionResult repeated = next(&memory, &cpu);
    const int next_ok = repeated.flow == LUFIA2_EXECUTION_RETURNED && repeated.pc == next_pc &&
        Read(&bus, counter) == 0x02u && Read(&bus, STREAM) == 0x24u &&
        Read(&bus, STREAM + 1u) == 0x81u;
    free(bus.bytes);
    return start_ok && next_ok;
}

static int RunUncountedRepeat(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    const uint16_t slot = 0x4f8fu;
    Init(&cpu, slot);
    Write(&bus, STREAM, 0x23u); Write(&bus, STREAM + 1u, 0x81u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x958123u, 0x00u); Write(&bus, 0x958124u, 0x90u);
    const Lufia2ExecutionResult begin = Lufia2BattleEffectRepeatStart(&memory, &cpu);
    const int started = begin.flow == LUFIA2_EXECUTION_RETURNED && begin.pc == 0x8191acu &&
        Read(&bus, STREAM) == 0x00u && Read(&bus, STREAM + 1u) == 0x90u &&
        Read(&bus, EFFECT_POOL + slot + 5u) == 0x25u &&
        Read(&bus, EFFECT_POOL + slot + 6u) == 0x81u;
    const Lufia2ExecutionResult repeat = Lufia2BattleEffectRepeatJump(&memory, &cpu);
    const int returned = repeat.flow == LUFIA2_EXECUTION_RETURNED && repeat.pc == 0x8191b6u &&
        Read(&bus, STREAM) == 0x25u && Read(&bus, STREAM + 1u) == 0x81u &&
        Read(&bus, STREAM + 2u) == 0x95u && cpu.data_bank == 0x7eu;
    free(bus.bytes);
    return started && returned;
}

static int RunSkipArgument(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    Init(&cpu, 0x4f8fu);
    Write(&bus, STREAM, 0x23u); Write(&bus, STREAM + 1u, 0x81u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x958123u, 0x7au);
    const Lufia2ExecutionResult result = Lufia2BattleEffectSkipArgument(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x819babu &&
        Read(&bus, STREAM) == 0x24u && Read(&bus, STREAM + 1u) == 0x81u &&
        Read(&bus, STREAM + 2u) == 0x95u && cpu.accumulator_is_8_bit;
    free(bus.bytes);
    return ok;
}

static int RunFieldBranch(uint8_t field, uint16_t expected_stream) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    const uint16_t slot = 0x4f8fu;
    Init(&cpu, slot);
    Write(&bus, STREAM, 0x23u); Write(&bus, STREAM + 1u, 0x81u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x958123u, 0x00u); Write(&bus, 0x958124u, 0x90u);
    Write(&bus, 0x958125u, 0x01u);
    Write(&bus, 0x958126u, 0x42u); Write(&bus, 0x958127u, 0x99u);
    Write(&bus, 0x7e4f90u, field);
    const Lufia2ExecutionResult result = Lufia2BattleEffectBranchIfField(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8191f1u &&
        Read(&bus, STREAM) == (uint8_t)expected_stream &&
        Read(&bus, STREAM + 1u) == (uint8_t)(expected_stream >> 8) &&
        Read(&bus, STREAM + 2u) == 0x95u && cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int jump = RunJump();
    const int counted = RunCountedLoop();
    const int uncounted = RunUncountedRepeat();
    const int level2 = RunCountedLevel(Lufia2BattleEffectLoopStart2, Lufia2BattleEffectLoopNext2,
                                       10u, 0x819514u, 0x819566u);
    const int level3 = RunCountedLevel(Lufia2BattleEffectLoopStart3, Lufia2BattleEffectLoopNext3,
                                       13u, 0x819529u, 0x81957au);
    const int level4 = RunCountedLevel(Lufia2BattleEffectLoopStart4, Lufia2BattleEffectLoopNext4,
                                       16u, 0x81953eu, 0x81958eu);
    const int field_match = RunFieldBranch(0x42u, 0x9000u);
    const int field_miss = RunFieldBranch(0x41u, 0x8127u);
    const int skip = RunSkipArgument();
    if (!jump || !counted || !uncounted || !level2 || !level3 || !level4 ||
        !field_match || !field_miss || !skip) {
        fprintf(stderr, "battle effect flow checks: jump=%d counted=%d uncounted=%d levels=%d%d%d field=%d%d skip=%d\n",
                jump, counted, uncounted, level2, level3, level4, field_match, field_miss, skip);
        return 1;
    }
    puts("battle effect flow checks: 9 passed (jump, repeats, four counted levels, field branch, byte skip)");
    return 0;
}
