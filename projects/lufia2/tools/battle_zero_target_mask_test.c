#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, INITIAL_MASK = 0x7ff4d8, SOURCE = 0x7f2000, SOURCE_PTR = 0xb5, TARGET_COUNT = 0x09f3, ACTION_TARGET_COUNT = 0x0a05 };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *ctx, uint32_t address) { return ((Bus *)ctx)->bytes[address & 0x00ffffffu]; }
static void Write(void *ctx, uint32_t address, uint8_t value) { ((Bus *)ctx)->bytes[address & 0x00ffffffu] = value; }
static uint8_t UnexpectedChild(void *ctx, Lufia2CpuState *cpu, uint32_t target, uint32_t site, uint8_t frame_size) {
    unsigned *calls = ctx;
    (void)cpu; (void)target; (void)site; (void)frame_size;
    ++*calls;
    return 0u;
}
int main(void) {
    Bus bus = { calloc(BUS_SIZE, 1u) };
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    unsigned calls = 0u;
    if (!bus.bytes) return 2;
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[SOURCE_PTR] = 0x00u;
    bus.bytes[SOURCE_PTR + 1u] = 0x20u;
    bus.bytes[SOURCE_PTR + 2u] = 0x7fu;
    bus.bytes[SOURCE + 12u] = 0x00u;
    bus.bytes[SOURCE + 13u] = 0x01u; /* multi-target scale flag */
    const Lufia2ExecutionResult result = Lufia2BattlePrepareTargetedAction(
        &memory, &cpu, UnexpectedChild, &calls);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85cf67u ||
        calls != 0u || bus.bytes[((uint32_t)0x7fu << 16) + TARGET_COUNT] != 0u ||
        bus.bytes[((uint32_t)0x7fu << 16) + TARGET_COUNT + 1u] != 0u ||
        bus.bytes[((uint32_t)0x7fu << 16) + ACTION_TARGET_COUNT] != 0u ||
        bus.bytes[((uint32_t)0x7fu << 16) + ACTION_TARGET_COUNT + 1u] != 0u) {
        fprintf(stderr, "FAIL flow=%u pc=$%06X calls=%u count=%u\n",
                (unsigned)result.flow, result.pc, calls,
                bus.bytes[((uint32_t)0x7fu << 16) + TARGET_COUNT]);
        free(bus.bytes);
        return 1;
    }
    puts("zero-target mask check: passed");
    free(bus.bytes);
    return 0;
}

