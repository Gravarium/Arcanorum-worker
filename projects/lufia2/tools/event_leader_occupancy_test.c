#include "core/cpu_internal.h"
#include "field/event_script_internal.h"
#include "lufia2/field.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ACTOR_SLOT_DP = 0x00a7,
    ACTOR_STATE = 0x800622,
    ACTOR_TILE_X = 0x8006ba,
    ACTOR_TILE_Y = 0x8006e2,
    ACTOR_SPRITE = 0x8005d2,
    ACTOR_SOLID_STATE = 0x7fe216,
    CELL_MULTIPLIER_RESULT = 0x004216,
    CELL_ATTRIBUTES = 0x7e4000,
    CELL_INDEX = 17
};
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static int RunCase(uint16_t handler, uint8_t initial_state, uint8_t actor_long_state,
                   uint8_t sprite, uint8_t first_before, uint8_t second_before,
                   uint8_t expected_first, uint8_t expected_second, uint8_t expected_state) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory;
    Lufia2CpuState cpu = {0};
    EventRun run = {0};
    uint32_t handoff = 0u;
    if (!bus.bytes) return 0;
    memory = (Lufia2Memory){Read, Write, &bus, NULL, NULL};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[ACTOR_SLOT_DP] = 3u;
    bus.bytes[ACTOR_STATE] = initial_state;
    bus.bytes[ACTOR_TILE_X] = 5u;
    bus.bytes[ACTOR_TILE_Y] = 6u;
    bus.bytes[ACTOR_SPRITE] = sprite;
    bus.bytes[ACTOR_SOLID_STATE + 0u] = actor_long_state;
    bus.bytes[CELL_MULTIPLIER_RESULT] = (uint8_t)(CELL_INDEX - 5u);
    bus.bytes[CELL_MULTIPLIER_RESULT + 1u] = 0u;
    bus.bytes[CELL_ATTRIBUTES + CELL_INDEX] = first_before;
    bus.bytes[CELL_ATTRIBUTES + CELL_INDEX + 1u] = second_before;
    const unsigned flow = Lufia2EventActorOpcode(&memory, &cpu, handler, &run, &handoff);
    const int ok = flow == EVENT_OPCODE_NEXT && cpu.program_bank == 0x80u &&
        bus.bytes[ACTOR_SLOT_DP] == 3u && bus.bytes[ACTOR_STATE] == expected_state &&
        bus.bytes[CELL_ATTRIBUTES + CELL_INDEX] == expected_first &&
        bus.bytes[CELL_ATTRIBUTES + CELL_INDEX + 1u] == expected_second;
    if (!ok) {
        fprintf(stderr, "handler %04x flow=%u state=%02x slot=%u cell=%02x/%02x expected=%02x/%02x\n",
                handler, flow, bus.bytes[ACTOR_STATE], bus.bytes[ACTOR_SLOT_DP],
                bus.bytes[CELL_ATTRIBUTES + CELL_INDEX], bus.bytes[CELL_ATTRIBUTES + CELL_INDEX + 1u],
                expected_first, expected_second);
    }
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)RunCase(EVENT_OP_B6, 0x80u, 1u, 0x20u, 0xa5u, 0x5bu, 0xa4u, 0x5bu, 0x82u);
    checks += (unsigned)RunCase(EVENT_OP_B6, 0x00u, 2u, 0x20u, 0xa5u, 0x5bu, 0xa4u, 0x5au, 0x02u);
    checks += (unsigned)RunCase(EVENT_OP_B7, 0x82u, 1u, 0x20u, 0xa4u, 0x5au, 0xa5u, 0x5au, 0x80u);
    checks += (unsigned)RunCase(EVENT_OP_B7, 0x00u, 2u, 0x72u, 0xa4u, 0x5au, 0xa5u, 0x5au, 0x00u);
    checks += (unsigned)RunCase(EVENT_OP_B7, 0x00u, 2u, 0x20u, 0xa4u, 0x5au, 0xa5u, 0x5bu, 0x00u);
    if (checks != 5u) {
        fprintf(stderr, "event leader occupancy checks: %u/5 passed\n", checks);
        return 1;
    }
    printf("event leader occupancy checks: %u passed\n", checks);
    return 0;
}
