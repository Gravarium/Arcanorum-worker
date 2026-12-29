#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, ACTOR_INDEX = 0x97fe26u, ENEMY_PTRS = 0x0a6eu, GROUP_FLAGS = 0x134bu };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *ctx, uint32_t address) { return ((Bus *)ctx)->bytes[address & 0x00ffffffu]; }
static void Write(void *ctx, uint32_t address, uint8_t value) { ((Bus *)ctx)->bytes[address & 0x00ffffffu] = value; }
static void Check(int condition, const char *label, unsigned *checks) {
    if (!condition) { fprintf(stderr, "FAIL: %s\n", label); exit(1); }
    ++*checks;
}
static Lufia2CpuState Cpu(uint8_t actor) {
    Lufia2CpuState cpu = { 0 };
    cpu.accumulator = actor;
    cpu.program_bank = 0x85u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    return cpu;
}
int main(void) {
    Bus bus = { calloc(BUS_SIZE, 1u) };
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    unsigned checks = 0u;
    if (!bus.bytes) return 2;

    /* Non-enemy marker: lookup value's bit 1 becomes the returned 0/1 flag. */
    Lufia2CpuState cpu = Cpu(5u);
    bus.bytes[ACTOR_INDEX + 5u] = 2u;
    Lufia2ExecutionResult result = Lufia2BattleReadActorBiasFlag(&memory, &cpu);
    Check(result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85d096u &&
          (uint8_t)cpu.accumulator == 1u, "party-side lookup bit", &checks);

    /* Enemy marker: highest active enemy's nonzero group flag selects scan entry;
     * the marker's actor-index entry selects the group flag XOR 1. */
    cpu = Cpu(0x85u);
    bus.bytes[ENEMY_PTRS + 10u] = 0x00u;
    bus.bytes[ENEMY_PTRS + 11u] = 0x30u;
    bus.bytes[0x300fu] = 0u;
    bus.bytes[GROUP_FLAGS + 5u] = 1u;
    bus.bytes[ACTOR_INDEX + 5u] = 2u;
    bus.bytes[GROUP_FLAGS + 2u] = 0u;
    result = Lufia2BattleReadActorBiasFlag(&memory, &cpu);
    Check(result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85d0ccu &&
          (uint8_t)cpu.accumulator == 1u, "enemy group flag complement", &checks);

    bus.bytes[GROUP_FLAGS + 2u] = 1u;
    cpu = Cpu(0x85u);
    result = Lufia2BattleReadActorBiasFlag(&memory, &cpu);
    Check(result.flow == LUFIA2_EXECUTION_RETURNED && (uint8_t)cpu.accumulator == 0u,
          "mapped group flag one returns zero", &checks);

    cpu = Cpu(0x85u);
    bus.bytes[ENEMY_PTRS + 10u] = 0u;
    bus.bytes[ENEMY_PTRS + 11u] = 0u;
    result = Lufia2BattleReadActorBiasFlag(&memory, &cpu);
    Check(result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85d0b5u &&
          (uint8_t)cpu.accumulator == 0u, "no active enemy fallback", &checks);

    printf("battle actor bias flag checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
