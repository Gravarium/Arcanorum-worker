#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    SCRIPT_SLOTS = 0x7e4f8fu,
    ACTOR_SLOTS = 0x7e54b7u,
    ACTIVE_COUNT = 0x7e1becu,
    SPAWN_SCRIPT = 0x7e1494u,
    SPAWN_POSITION = 0x7e1496u,
    SPAWN_ATTRIBUTES = 0x7e1498u,
    STREAM = 0x00c3u
};
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
typedef Lufia2ExecutionResult (*SpawnCommand)(const Lufia2Memory *, Lufia2CpuState *);

static int RunPreset(SpawnCommand command, uint8_t x, uint8_t y, uint8_t angle,
                     uint16_t expected_cursor) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x4f8fu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    for (unsigned i = 0u; i < 30u; ++i) Write(&bus, SCRIPT_SLOTS + i * 0x2cu, 1u);
    for (unsigned i = 0u; i < 64u; ++i) Write(&bus, ACTOR_SLOTS + i * 0x2du, 1u);
    Write(&bus, ACTIVE_COUNT, 94u);
    Write(&bus, STREAM, 0x23u); Write(&bus, STREAM + 1u, 0x81u); Write(&bus, STREAM + 2u, 0x95u);
    Write(&bus, 0x958123u, 0x21u); Write(&bus, 0x958124u, 0x43u); Write(&bus, 0x958125u, 0x37u);
    const Lufia2ExecutionResult result = command(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == 0x818fa8u &&
        Read(&bus, SPAWN_SCRIPT) == 0x21u && Read(&bus, SPAWN_SCRIPT + 1u) == 0x43u &&
        Read(&bus, SPAWN_POSITION) == x && Read(&bus, SPAWN_POSITION + 1u) == y &&
        Read(&bus, SPAWN_ATTRIBUTES) == angle &&
        Read(&bus, STREAM) == (uint8_t)expected_cursor &&
        Read(&bus, STREAM + 1u) == (uint8_t)(expected_cursor >> 8) &&
        Read(&bus, ACTIVE_COUNT) == 94u && cpu.stack == 0x1feeu;
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int stationary = RunPreset(Lufia2BattleEffectSpawnStationaryActor, 0u, 0u, 0u, 0x8125u);
    const int half_turn = RunPreset(Lufia2BattleEffectSpawnHalfTurnActor, 0u, 0u, 0x80u, 0x8125u);
    const int angle = RunPreset(Lufia2BattleEffectSpawnActorWithAngle, 0u, 0u, 0x37u, 0x8126u);
    const int diagonal = RunPreset(Lufia2BattleEffectSpawnOffsetActor, 0x32u, 0x32u, 0x20u, 0x8125u);
    const int moving = RunPreset(Lufia2BattleEffectSpawnUnshiftedMovingActor, 0u, 0u, 0u, 0x8125u);
    const int moving_half = RunPreset(Lufia2BattleEffectSpawnHalfTurnMovingActor, 0u, 0u, 0x80u, 0x8125u);
    const int rightward = RunPreset(Lufia2BattleEffectSpawnRightwardActor, 0x10u, 0u, 0u, 0x8125u);
    const int upward = RunPreset(Lufia2BattleEffectSpawnUpwardActor, 0u, 0xf0u, 0u, 0x8125u);
    const int moving_angle = RunPreset(Lufia2BattleEffectSpawnMovingActorWithAngle, 0u, 0u, 0x37u, 0x8126u);
    const int vertical_speed = RunPreset(Lufia2BattleEffectSpawnActorWithVerticalSpeed, 0u, 0x37u, 0u, 0x8126u);
    if (!stationary || !half_turn || !angle || !diagonal || !moving || !moving_half ||
        !rightward || !upward || !moving_angle || !vertical_speed) {
        fprintf(stderr, "battle effect actor presets: static=%d%d%d%d moving=%d%d%d%d%d%d\n",
                stationary, half_turn, angle, diagonal, moving, moving_half,
                rightward, upward, moving_angle, vertical_speed);
        return 1;
    }
    puts("battle effect actor presets: 10 passed (stationary/moving presets and stream operands)");
    return 0;
}
