#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, DP_PRIORITY = 0x56, DP_SPREAD = 0x54,
       DP_PRODUCT = 0x4e, DP_FACTOR = 0x50, DP_PRODUCT_RESULT = 0x51,
       DP_RANGE = 0x58,
       DP_SUM = 0x5a };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint16_t fractions[2];
    uint16_t ranges[2];
    unsigned fraction_calls;
    unsigned multiply_calls;
} ChildState;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint16_t Read16(const Bus *bus, unsigned address) {
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}
static void Write16(Bus *bus, unsigned address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    Bus *bus = state->memory->context;
    (void)site;
    if (target == 0x80834cu) {
        const uint32_t product = (uint32_t)Read16(bus, DP_PRODUCT) * bus->bytes[DP_FACTOR];
        bus->bytes[DP_PRODUCT_RESULT] = (uint8_t)product;
        bus->bytes[DP_PRODUCT_RESULT + 1u] = (uint8_t)(product >> 8);
        bus->bytes[DP_PRODUCT_RESULT + 2u] = (uint8_t)(product >> 16);
        ++state->multiply_calls;
    } else if (target == 0x85dceau && state->fraction_calls < 2u) {
        const unsigned call = state->fraction_calls++;
        state->ranges[call] = Read16(bus, DP_RANGE);
        LoadA16(cpu, state->fractions[call]);
    } else {
        return 0u;
    }
    SimulateRtlFrame(state->memory, cpu);
    return frame_size == 3u;
}
static int RunCase(uint16_t priority, uint8_t spread, uint16_t first,
                   uint16_t second, uint16_t expected_range,
                   uint16_t expected_priority) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {&memory, {first, second}, {0u, 0u}, 0u, 0u};
    if (!bus.bytes) return 0;
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, DP_PRIORITY, priority);
    bus.bytes[DP_SPREAD] = spread;
    const Lufia2ExecutionResult result = Lufia2BattleRandomizeTurnPriority(&memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85dd62u &&
        Read16(&bus, DP_PRIORITY) == expected_priority &&
        child.ranges[0] == expected_range && child.ranges[1] == expected_range &&
        child.fraction_calls == 2u && child.multiply_calls == 1u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x97u && cpu.accumulator_is_8_bit;
    if (!ok) fprintf(stderr, "P=%04x spread=%u got=%04x range=%u/%u calls=%u mul=%u flow=%u pc=%06x S=%04x DB=%02x M=%u\n",
        priority, spread, Read16(&bus, DP_PRIORITY), child.ranges[0], child.ranges[1],
        child.fraction_calls, child.multiply_calls, result.flow, result.pc,
        cpu.stack, cpu.data_bank, cpu.accumulator_is_8_bit);
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)RunCase(0u, 13u, 0u, 0u, 1u, 0u); /* wrapped P-R uses D=0 */
    checks += (unsigned)RunCase(20u, 13u, 1u, 2u, 3u, 20u); /* H=1 => R=3 */
    checks += (unsigned)RunCase(0xffffu, 0u, 1u, 1u, 1u, 0xffffu); /* zero spread gives R=1 */
    checks += (unsigned)RunCase(0xffffu, 13u, 3328u, 3328u, 3329u, 0xffffu); /* carry saturates */
    if (checks != 4u) {
        fprintf(stderr, "FAIL battle turn-priority cases: %u/4 passed\n", checks);
        return 1;
    }
    printf("battle turn-priority checks: %u passed\n", checks);
    return 0;
}
