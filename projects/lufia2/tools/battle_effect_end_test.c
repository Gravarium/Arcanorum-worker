#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SCRIPT_SLOTS = 0x7e4f8fu, ACTIVE_COUNT = 0x7e1becu };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static int Run(uint8_t count, uint8_t slot_offset, uint8_t expected_count) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory;
    Lufia2CpuState cpu = {0};
    if (!bus.bytes) return 0;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.y = (uint16_t)(0x4f8fu + slot_offset);
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    SimulateJsrFrame(&memory, &cpu, 0x8aa6u);
    bus.bytes[ACTIVE_COUNT] = count;
    bus.bytes[SCRIPT_SLOTS + slot_offset] = 0x7fu;
    const Lufia2ExecutionResult result = Lufia2BattleEffectEnd(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x818c59u && bus.bytes[ACTIVE_COUNT] == expected_count &&
        bus.bytes[SCRIPT_SLOTS + slot_offset] == 0u &&
        cpu.data_bank == 0x7eu && cpu.direct_page == 0u;
    if (!ok) fprintf(stderr, "effect end debug: flow=%u pc=%06x active=%02x count=%02x stack=%04x DBR=%02x\n",
        (unsigned)result.flow, result.pc, bus.bytes[SCRIPT_SLOTS + slot_offset],
        bus.bytes[ACTIVE_COUNT], cpu.stack, cpu.data_bank);
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int normal = Run(1u, 0x2cu, 0u);
    const int underflow = Run(0u, 0x00u, 0xffu);
    if (!normal || !underflow) {
        fprintf(stderr, "battle effect end checks: normal=%d underflow=%d\n", normal, underflow);
        return 1;
    }
    puts("battle effect end checks: 2 passed (zero-count wrap is source behavior)");
    return 0;
}
