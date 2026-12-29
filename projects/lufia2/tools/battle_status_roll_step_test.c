#include "lufia2/battle_status_roll_steps.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, ACTION_RECORD = 0x7f4400, ACTION_PTR = 0x00b8, STATUS_MASK_DP = 0x0054 };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static int Run(uint32_t entry, uint8_t random_value, uint8_t chance,
               uint8_t expected_mask, uint16_t expected_y, uint32_t expected_pc) {
    Bus bus = { calloc(BUS_SIZE, 1u) };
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
int main(void) {
    unsigned passed = 0u;
    passed += (unsigned)Run(0x85d43fu, 50u, 51u, 2u, 0x74u, 0x85d439u);
    passed += (unsigned)Run(0x85d43fu, 51u, 51u, 3u, 0x74u, 0x85d439u);
    passed += (unsigned)Run(0x85d40du, 99u, 100u, 2u, 0x76u, 0x85d407u);
    passed += (unsigned)Run(0x85d40du, 100u, 100u, 3u, 0x76u, 0x85d407u);
    if (passed != 4u) {
        fprintf(stderr, "FAIL battle status-roll step: %u/4 passed\n", passed);
        return 1;
    }
    printf("battle status-roll step checks: %u passed\n", passed);
    return 0;
}
