#include "core/child_call.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ACTION_ACTOR = 0x7ff44eu,
    ACTION_TARGET_MASK = 0x7ff450u,
    ACTION_TYPE = 0x7ff454u,
    ACTION_PARAMETER = 0x7ff456u,
    BATTLE_RECORD_STATUS = 0x000fu,
    BATTLE_RECORD_EQUIPMENT = 0x0066u,
    CAPSULE_ACTOR_MARKER = 0x10u,
    TURN_SELECTED = 0x10u,
    ATTACK_ACTION = 1u,
    TEST_RECORD_OFFSET = 0x1000u,
    CHILD_TARGET_RECORD = 0x81b2b5u,
    CHILD_RANDOM_BELOW_TWO = 0x808299u
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    uint16_t record_offset;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (frame_size != 3u) return 0u;
    if (target == CHILD_TARGET_RECORD) {
        cpu->x = state->record_offset;
    } else if (target == CHILD_RANDOM_BELOW_TWO) {
        cpu->accumulator = 1u;
    } else {
        return 0u;
    }
    SimulateRtlFrame(state->memory, cpu);
    ++state->calls;
    return 1u;
}

static int RunCase(const Lufia2Memory *memory, Bus *bus, uint8_t actor,
                   uint16_t expected_parameter, uint16_t equipment_word) {
    bus->bytes[ACTION_ACTOR] = actor;
    bus->bytes[ACTION_TYPE] = 0xa5u;
    Write16(bus, ACTION_PARAMETER, 0xbeefu);
    bus->bytes[(0x970000u + BATTLE_RECORD_STATUS + TEST_RECORD_OFFSET) &
               0x00ffffffu] = TURN_SELECTED;
    Write16(bus, 0x970000u + BATTLE_RECORD_EQUIPMENT + TEST_RECORD_OFFSET,
            equipment_word);

    ChildState child = {memory, 0u, TEST_RECORD_OFFSET};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.direct_page = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    const Lufia2ExecutionResult result = Lufia2BattleFollowupAction(
        memory, &cpu, Child, &child);
    if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != 0x81a832u ||
        child.calls != 2u || cpu.stack != 0x1ff0u || cpu.direct_page != 0u ||
        cpu.data_bank != 0x97u) {
        fprintf(stderr, "FAIL follow-up actor=$%02X flow=%u pc=$%06X calls=%u "
                        "stack=$%04X D=$%04X DB=$%02X\n",
                actor, (unsigned)result.flow, result.pc, child.calls,
                cpu.stack, cpu.direct_page, cpu.data_bank);
        return 1;
    }
    const uint16_t actual_parameter = (uint16_t)(bus->bytes[ACTION_PARAMETER] |
        ((uint16_t)bus->bytes[ACTION_PARAMETER + 1u] << 8));
    if (actual_parameter != expected_parameter ||
        bus->bytes[ACTION_TYPE] != ATTACK_ACTION) {
        fprintf(stderr, "FAIL actor=$%02X parameter=$%04X expected=$%04X type=$%02X\n",
                actor, actual_parameter, expected_parameter,
                bus->bytes[ACTION_TYPE]);
        return 1;
    }
    return 0;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};

    const int capsule_case = RunCase(&memory, &bus, CAPSULE_ACTOR_MARKER, 0u,
                                     0x1234u);
    const int party_case = RunCase(&memory, &bus, 0u, 0x0034u, 0x0234u);
    free(bus.bytes);
    if (capsule_case || party_case) return 1;
    puts("battle capsule follow-up parameter checks: 2 passed");
    return 0;
}
