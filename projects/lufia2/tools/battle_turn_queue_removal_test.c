#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, TURN_QUEUE = 0x851b8c,
       SCRIPT_CONTEXT = 0x850a13, ACTOR_MASK = 0x8509fa };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}
static void SetEntry(Bus *bus, unsigned slot, uint8_t actor, uint16_t priority) {
    const uint32_t address = TURN_QUEUE + slot * 3u;
    bus->bytes[address] = actor;
    bus->bytes[address + 1u] = (uint8_t)priority;
    bus->bytes[address + 2u] = (uint8_t)(priority >> 8);
}
static int Init(Bus *bus, Lufia2Memory *memory, Lufia2CpuState *cpu) {
    bus->bytes = calloc(BUS_SIZE, 1u);
    if (!bus->bytes) return 0;
    *memory = (Lufia2Memory){Read, Write, bus, NULL, NULL};
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x85u;
    cpu->data_bank = 0x85u;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    return 1;
}
static int CheckRemoved(unsigned removed_slot, uint8_t target) {
    Bus bus = {0};
    Lufia2Memory memory;
    Lufia2CpuState cpu;
    static const uint8_t actors[4] = {0x81u, 0x82u, 0x83u, 0x84u};
    static const uint16_t priorities[4] = {0x100u, 0x200u, 0x300u, 0x400u};
    unsigned slot;
    if (!Init(&bus, &memory, &cpu)) return 0;
    for (slot = 0u; slot < 4u; ++slot) SetEntry(&bus, slot, actors[slot], priorities[slot]);
    LoadA8(&cpu, target);
    const Lufia2ExecutionResult result = Lufia2BattleRemoveTurnQueueActor(&memory, &cpu);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8593b6u &&
             cpu.stack == 0x1ff0u && cpu.data_bank == 0x85u;
    if (removed_slot < 4u) {
        for (slot = 0u; slot < 3u; ++slot) {
            const unsigned source = slot < removed_slot ? slot : slot + 1u;
            const uint32_t address = TURN_QUEUE + slot * 3u;
            if (bus.bytes[address] != actors[source] || Read16(&bus, address + 1u) != priorities[source]) ok = 0;
        }
        if (bus.bytes[TURN_QUEUE + 9u] != 0u) ok = 0;
    } else {
        for (slot = 0u; slot < 4u; ++slot) {
            const uint32_t address = TURN_QUEUE + slot * 3u;
            if (bus.bytes[address] != actors[slot] || Read16(&bus, address + 1u) != priorities[slot]) ok = 0;
        }
    }
    free(bus.bytes);
    return ok;
}
static int CheckInvalidation(void) {
    Bus bus = {0};
    Lufia2Memory memory;
    Lufia2CpuState cpu;
    static const uint8_t actors[5] = {0x81u, 0x82u, 0x82u, 0x83u, 0u};
    unsigned slot;
    if (!Init(&bus, &memory, &cpu)) return 0;
    bus.bytes[SCRIPT_CONTEXT] = 1u;
    bus.bytes[ACTOR_MASK] = 0x82u;
    for (slot = 0u; slot < 5u; ++slot) SetEntry(&bus, slot, actors[slot], (uint16_t)(0x100u + slot));
    const Lufia2ExecutionResult result = Lufia2BattleInvalidateTurnQueueActor(&memory, &cpu);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85da10u &&
             cpu.stack == 0x1ff0u && bus.bytes[TURN_QUEUE] == 0x81u &&
             bus.bytes[TURN_QUEUE + 3u] == 0xffu && bus.bytes[TURN_QUEUE + 6u] == 0xffu &&
             bus.bytes[TURN_QUEUE + 9u] == 0x83u && bus.bytes[TURN_QUEUE + 12u] == 0u;
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)CheckRemoved(0u, 0x81u);
    checks += (unsigned)CheckRemoved(1u, 0x82u);
    checks += (unsigned)CheckRemoved(3u, 0x84u);
    checks += (unsigned)CheckRemoved(4u, 0x99u);
    checks += (unsigned)CheckInvalidation();
    if (checks != 5u) {
        fprintf(stderr, "battle turn queue maintenance checks: %u/5 passed\n", checks);
        return 1;
    }
    printf("battle turn queue maintenance checks: %u passed\n", checks);
    return 0;
}
