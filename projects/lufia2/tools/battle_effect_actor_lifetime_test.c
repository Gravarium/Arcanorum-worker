#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    SCRIPT_ROOT = 0x7e4f8fu,
    ACTOR_SLOTS = 0x7e54b7u,
    ACTIVE_COUNT = 0x7e1becu,
    SPAWN_STREAM = 0x7e1494u,
    SPAWN_POSITION = 0x7e1496u,
    SPAWN_ATTRIBUTES = 0x7e1498u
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

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory;
    Lufia2CpuState cpu = {0};
    if (!bus.bytes) return 1;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x4f8fu;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[ACTIVE_COUNT] = 1u;
    Write16(&bus, SPAWN_STREAM, 0x4321u);
    bus.bytes[SPAWN_POSITION] = 2u;
    bus.bytes[SPAWN_POSITION + 1u] = 0xfeu;
    bus.bytes[SPAWN_ATTRIBUTES] = 0x33u;
    Write16(&bus, SCRIPT_ROOT + 0x1bu, 3u);
    Write16(&bus, SCRIPT_ROOT + 0x1du, 1u);
    Write16(&bus, SCRIPT_ROOT + 0x1fu, 10u);
    Write16(&bus, SCRIPT_ROOT + 0x21u, 20u);
    const Lufia2ExecutionResult spawn = Lufia2BattleEffectSpawnActor(&memory, &cpu);
    const uint32_t actor = ACTOR_SLOTS;
    int ok = spawn.flow == LUFIA2_EXECUTION_RETURNED &&
        bus.bytes[ACTIVE_COUNT] == 2u && bus.bytes[actor] == 1u &&
        bus.bytes[actor + 1u] == 1u && bus.bytes[actor + 2u] == 1u &&
        Read16(&bus, actor + 3u) == 0x4321u &&
        Read16(&bus, actor + 0x1bu) == 0u && Read16(&bus, actor + 0x1du) == 0u &&
        Read16(&bus, actor + 0x1fu) == 15u && Read16(&bus, actor + 0x21u) == 19u &&
        bus.bytes[actor + 0x23u] == 0x33u && bus.bytes[actor + 0x24u] == 0x33u &&
        bus.bytes[actor + 0x25u] == 0xffu && bus.bytes[actor + 0x26u] == 0u;
    cpu.y = 0x54b7u;
    SimulateJsrFrame(&memory, &cpu, 0x8b17u);
    const Lufia2ExecutionResult end = Lufia2BattleEffectEnd(&memory, &cpu);
    ok = ok && end.flow == LUFIA2_EXECUTION_RETURNED && end.pc == 0x818c59u &&
        bus.bytes[actor] == 0u && bus.bytes[ACTIVE_COUNT] == 1u && cpu.stack == 0x1ff0u;
    free(bus.bytes);
    if (!ok) {
        fprintf(stderr, "battle effect actor lifetime check failed (spawn pc=%06x, end pc=%06x)\n",
            spawn.pc, end.pc);
        return 1;
    }
    puts("battle effect actor lifetime checks: passed (spawn increments and shared END decrements)");
    return 0;
}
