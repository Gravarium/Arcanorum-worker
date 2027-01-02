#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, TARGET_COUNT = 0x7e4f0au, ACTIVE_COUNT = 0x7e1becu,
       FIRST_ENEMY = 0x7e4f0bu, STREAM = 0x00c3u };
typedef struct Bus { uint8_t *bytes; unsigned child_calls; unsigned enemy_target_reads; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if (address >= FIRST_ENEMY + 10u &&
        address < FIRST_ENEMY + 256u * 11u &&
        (address - (FIRST_ENEMY + 10u)) % 11u == 0u)
        bus->enemy_target_reads++;
    return bus->bytes[address];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint8_t Child(void *context, Lufia2CpuState *cpu,
                     uint32_t target, uint32_t site, uint8_t frame_size) {
    Bus *bus = context;
    (void)cpu; (void)target; (void)site; (void)frame_size;
    bus->child_calls++;
    return 1u;
}

static int RunCount(uint8_t target_count, unsigned expected_records) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.y = 0x4f8fu; cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write(&bus, STREAM, 0x23u); Write(&bus, STREAM + 1u, 0x81u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x958123u, 0x21u); Write(&bus, 0x958124u, 0x43u);
    Write(&bus, TARGET_COUNT, target_count);
    const Lufia2ExecutionResult result = Lufia2BattleEffectSpawnEnemyScripts(
        &memory, &cpu, Child, &bus);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8194c9u &&
        Read(&bus, STREAM) == 0x25u && Read(&bus, STREAM + 1u) == 0x81u &&
        Read(&bus, ACTIVE_COUNT) == 0u && bus.child_calls == 0u &&
        bus.enemy_target_reads == expected_records &&
        cpu.y == 0x4f8fu && cpu.stack == 0x1ff0u;
    if (!ok)
        fprintf(stderr, "enemy script count=%u result=%u/$%06X child=%u active=%u reads=%u Y=$%04X stack=$%04X\n",
                target_count, result.flow, result.pc, bus.child_calls,
                Read(&bus, ACTIVE_COUNT), bus.enemy_target_reads, cpu.y, cpu.stack);
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int one = RunCount(1u, 1u);
    const int zero_wraps = RunCount(0u, 256u);
    if (!one || !zero_wraps) {
        fprintf(stderr, "enemy script loop checks: one-record=%d zero-wrap-256=%d\n",
                one, zero_wraps);
        return 1;
    }
    puts("enemy script loop checks: 2 passed (one record; zero count wraps through 256 no-target rows)");
    return 0;
}
