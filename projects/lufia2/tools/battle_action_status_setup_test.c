#include "lufia2/battle_action_parameter_steps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, STATUS_MASK_DP = 0x54u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static int Run(uint8_t adding) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    const uint32_t entry = adding ? 0x85d432u : 0x85d400u;
    const uint16_t expected_y = adding ? 0x78u : 0x7au;
    const uint32_t expected_pc = adding ? 0x85d43bu : 0x85d409u;
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2BattleActionParameterStep(
        &memory, &cpu, entry);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == expected_pc &&
        cpu.y == expected_y && cpu.accumulator == 100u && bus.bytes[STATUS_MASK_DP] == 1u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit && !cpu.decimal && !cpu.direct_page;
    if (!ok) {
        fprintf(stderr, "status setup add=%u flow=%u pc=$%06X Y=$%04X A=$%04X mask=%u\n",
                adding, (unsigned)result.flow, result.pc, cpu.y, cpu.accumulator,
                bus.bytes[STATUS_MASK_DP]);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!Run(0u) || !Run(1u)) return 1;
    puts("battle status setup: add/remove seeds, Y offsets, random bound, and child continuation verified");
    return 0;
}
