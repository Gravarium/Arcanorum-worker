#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    SCRIPT_SLOTS = 0x7e4f8fu,
    SCRIPT_STRIDE = 0x2cu,
    ACTIVE_COUNT = 0x7e1becu,
    SPAWN_STREAM = 0x7e1494u,
    SPAWN_POSITION = 0x7e1496u
};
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
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}
static uint32_t Slot(unsigned index) { return SCRIPT_SLOTS + index * SCRIPT_STRIDE; }
static int Init(Bus *bus, Lufia2Memory *memory, Lufia2CpuState *cpu) {
    bus->bytes = calloc(BUS_SIZE, 1u);
    if (!bus->bytes) return 0;
    *memory = (Lufia2Memory){Read, Write, bus, NULL, NULL};
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x81u;
    cpu->data_bank = 0x7eu;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->y = 0x4f8fu;
    return 1;
}

static int FirstFreeSlot(void) {
    Bus bus = {0};
    Lufia2Memory memory;
    Lufia2CpuState cpu;
    if (!Init(&bus, &memory, &cpu)) return 0;
    bus.bytes[Slot(0u)] = 1u;
    bus.bytes[Slot(1u)] = 1u;
    bus.bytes[ACTIVE_COUNT] = 2u;
    Write16(&bus, SPAWN_STREAM, 0xa123u);
    bus.bytes[SPAWN_POSITION] = 0x20u;
    bus.bytes[SPAWN_POSITION + 1u] = 0x30u;
    for (unsigned i = 0u; i < 4u; ++i)
        Write16(&bus, Slot(0u) + 0x13u + i * 2u, (uint16_t)(0x1100u + i));
    bus.bytes[Slot(2u) + 2u] = 0xa5u;
    const Lufia2ExecutionResult result = Lufia2BattleEffectSpawnScript(&memory, &cpu);
    const uint32_t child = Slot(2u);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x81912bu &&
        cpu.stack == 0x1ff0u && bus.bytes[ACTIVE_COUNT] == 3u &&
        bus.bytes[child] == 1u && bus.bytes[child + 1u] == 1u &&
        bus.bytes[child + 2u] == 1u && Read16(&bus, child + 3u) == 0xa123u &&
        Read16(&bus, child + 0x1fu) == 0x20u && Read16(&bus, child + 0x21u) == 0x30u &&
        Read16(&bus, child + 0x1bu) == 0u && Read16(&bus, child + 0x1du) == 0u;
    for (unsigned i = 0u; i < 4u; ++i)
        if (Read16(&bus, child + 0x13u + i * 2u) != (uint16_t)(0x1100u + i)) ok = 0;
    free(bus.bytes);
    return ok;
}

static int FullPoolHandoff(void) {
    Bus bus = {0};
    Lufia2Memory memory;
    Lufia2CpuState cpu;
    if (!Init(&bus, &memory, &cpu)) return 0;
    for (unsigned i = 0u; i < 30u; ++i) bus.bytes[Slot(i)] = 1u;
    bus.bytes[ACTIVE_COUNT] = 30u;
    const Lufia2ExecutionResult result = Lufia2BattleEffectSpawnScript(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == 0x818fc2u &&
        cpu.stack == 0x1feeu && bus.bytes[ACTIVE_COUNT] == 30u;
    free(bus.bytes);
    return ok;
}

static int LastFreeSlotReaches94(void) {
    enum { ACTOR_SLOTS = 0x7e54b7u, ACTOR_STRIDE = 0x2du };
    Bus bus = {0};
    Lufia2Memory memory;
    Lufia2CpuState cpu;
    if (!Init(&bus, &memory, &cpu)) return 0;
    for (unsigned i = 0u; i < 29u; ++i) bus.bytes[Slot(i)] = 1u;
    for (unsigned i = 0u; i < 64u; ++i) bus.bytes[ACTOR_SLOTS + i * ACTOR_STRIDE] = 1u;
    bus.bytes[ACTIVE_COUNT] = 93u;
    Write16(&bus, SPAWN_STREAM, 0x9876u);
    bus.bytes[SPAWN_POSITION] = 0x12u;
    bus.bytes[SPAWN_POSITION + 1u] = 0x34u;
    const Lufia2ExecutionResult result = Lufia2BattleEffectSpawnScript(&memory, &cpu);
    const uint32_t child = Slot(29u);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x81912bu &&
        cpu.stack == 0x1ff0u && bus.bytes[ACTIVE_COUNT] == 94u &&
        bus.bytes[child] == 1u && bus.bytes[child + 1u] == 1u &&
        bus.bytes[child + 2u] == 1u && Read16(&bus, child + 3u) == 0x9876u &&
        Read16(&bus, child + 0x1fu) == 0x12u && Read16(&bus, child + 0x21u) == 0x34u;
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int first_free = FirstFreeSlot();
    const int full_pool = FullPoolHandoff();
    const int max_count = LastFreeSlotReaches94();
    if (!first_free || !full_pool || !max_count) {
        fprintf(stderr, "battle effect script spawn checks: first-free=%d full-pool=%d max-count=%d\n",
            first_free, full_pool, max_count);
        return 1;
    }
    puts("battle effect script spawn checks: 3 passed (first-free, full handoff, 93-to-94 count)");
    return 0;
}
