#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SCRIPT_ROOT = 0x7e4f8fu, ACTOR_SLOTS = 0x7e54b7u,
       ACTIVE_COUNT = 0x7e1becu, SPAWN_STREAM = 0x7e1494u,
       SPAWN_POSITION = 0x7e1496u, SPAWN_ATTRIBUTES = 0x7e1498u };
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
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 1;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.y = 0x4f8fu; cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write(&bus, ACTIVE_COUNT, 1u);
    Write16(&bus, SPAWN_STREAM, 0x4321u);
    Write(&bus, SPAWN_POSITION, 0x80u);
    Write(&bus, SPAWN_POSITION + 1u, 0xffu);
    Write(&bus, SPAWN_ATTRIBUTES, 0x33u);
    Write16(&bus, SCRIPT_ROOT + 0x13u, 0x1111u);
    Write16(&bus, SCRIPT_ROOT + 0x15u, 0x2222u);
    Write16(&bus, SCRIPT_ROOT + 0x17u, 0x3333u);
    Write16(&bus, SCRIPT_ROOT + 0x19u, 0x4444u);
    const Lufia2ExecutionResult result = Lufia2BattleEffectSpawnMovingActor(&memory, &cpu);
    const uint32_t actor = ACTOR_SLOTS;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8190deu &&
        Read(&bus, ACTIVE_COUNT) == 2u && Read(&bus, actor) == 1u &&
        Read16(&bus, actor + 3u) == 0x4321u &&
        Read16(&bus, actor + 0x1bu) == 0xff80u && Read16(&bus, actor + 0x1du) == 0xffffu &&
        Read16(&bus, actor + 0x13u) == 0x1111u && Read16(&bus, actor + 0x15u) == 0x2222u &&
        Read16(&bus, actor + 0x17u) == 0x3333u && Read16(&bus, actor + 0x19u) == 0x4444u &&
        Read(&bus, actor + 0x23u) == 0x33u && Read(&bus, actor + 0x24u) == 0x33u &&
        Read16(&bus, actor + 0x1fu) == 0u && Read16(&bus, actor + 0x21u) == 0u &&
        cpu.stack == 0x1ff0u;
    if (!ok)
        fprintf(stderr, "moving actor signed velocity result=%u/$%06X count=%u vx=$%04X vy=$%04X\n",
                result.flow, result.pc, Read(&bus, ACTIVE_COUNT),
                Read16(&bus, actor + 0x1bu), Read16(&bus, actor + 0x1du));
    free(bus.bytes);
    if (!ok) return 1;
    puts("battle effect moving actor checks: passed (signed-byte velocity, copied parameters, allocation)");
    return 0;
}
