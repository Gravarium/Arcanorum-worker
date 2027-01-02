#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SCRIPT_SLOTS = 0x7e4f8fu, ACTIVE_COUNT = 0x7e1becu,
       SPAWN_SCRIPT = 0x7e1494u, SPAWN_POSITION = 0x7e1496u, STREAM = 0x00c3u };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
typedef Lufia2ExecutionResult (*SpawnCommand)(const Lufia2Memory *, Lufia2CpuState *);

static int Run(SpawnCommand command, uint8_t x, uint8_t y, uint16_t cursor) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.y = 0x4f8fu; cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    for (unsigned slot = 0u; slot < 30u; ++slot)
        Write(&bus, SCRIPT_SLOTS + slot * 0x2cu, 1u);
    Write(&bus, ACTIVE_COUNT, 30u);
    Write(&bus, STREAM, 0x23u); Write(&bus, STREAM + 1u, 0x81u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x958123u, 0x21u); Write(&bus, 0x958124u, 0x43u); Write(&bus, 0x958125u, 0x77u);
    const Lufia2ExecutionResult result = command(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == 0x818fc2u &&
        Read(&bus, SPAWN_SCRIPT) == 0x21u && Read(&bus, SPAWN_SCRIPT + 1u) == 0x43u &&
        Read(&bus, SPAWN_POSITION) == x && Read(&bus, SPAWN_POSITION + 1u) == y &&
        Read(&bus, STREAM) == (uint8_t)cursor && Read(&bus, STREAM + 1u) == (uint8_t)(cursor >> 8) &&
        Read(&bus, ACTIVE_COUNT) == 30u;
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int zero = Run(Lufia2BattleEffectSpawnZeroPositionScript, 0u, 0u, 0x8125u);
    const int centered = Run(Lufia2BattleEffectSpawnCenteredScript, 0x80u, 0x77u, 0x8126u);
    if (!zero || !centered) {
        fprintf(stderr, "battle effect script command checks: zero=%d centered=%d\n", zero, centered);
        return 1;
    }
    puts("battle effect script commands: 2 passed (zero-position and centered spawn operands)");
    return 0;
}
