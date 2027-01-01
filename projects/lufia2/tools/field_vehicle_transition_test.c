#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/dp_scratch.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, DOWN = 0x23, ACTOR_UPDATE = 0x97 };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildFixture {
    const Lufia2Memory *memory;
    uint8_t attributes[2];
    unsigned attribute_reads;
    unsigned updates;
    uint8_t update_script;
    uint8_t bad_call;
} ChildFixture;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static void Write7e(Bus *bus, uint16_t address, uint8_t value) {
    Write(bus, 0x7e0000u | address, value);
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildFixture *fixture = context;
    (void)site;
    if (frame_size != 3u) {
        fixture->bad_call = 1u;
        return 0u;
    }
    if (target == 0x83fb71u && fixture->attribute_reads < 2u) {
        cpu->accumulator = fixture->attributes[fixture->attribute_reads++];
    } else if (target == 0x83fb12u) {
        if (cpu->accumulator != 0u) {
            fixture->bad_call = 1u;
            return 0u;
        }
        Write((void *)fixture->memory->context, DP_PROBE_Y,
              (uint8_t)(Read((void *)fixture->memory->context, DP_PROBE_Y) + 1u));
    } else if (target == 0x80b404u) {
        ++fixture->updates;
        fixture->update_script = Read((void *)fixture->memory->context,
                                      ACTOR_UPDATE);
    } else {
        fixture->bad_call = 1u;
        return 0u;
    }
    SimulateRtlFrame(fixture->memory, cpu);
    return 1u;
}

static int Run(uint8_t first_attribute, uint8_t second_attribute,
               uint8_t saved_map, uint8_t saved_x, uint8_t saved_y,
               uint8_t expected_flow, uint8_t expected_carry,
               uint8_t expected_updates, uint8_t expected_script) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x8eu;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write7e(&bus, WRAM_ACTOR_TILE_X, 10u);
    Write7e(&bus, WRAM_ACTOR_TILE_Y, 20u);
    Write7e(&bus, WRAM_FIELD_MAP_ID, 7u);
    Write7e(&bus, WRAM_UNK_7E089D, saved_map);
    Write7e(&bus, WRAM_UNK_7E08DD, saved_x);
    Write7e(&bus, WRAM_UNK_7E085D, saved_y);
    Write(&bus, DOWN, 0u);
    ChildFixture fixture = {
        .memory = &memory,
        .attributes = {first_attribute, second_attribute},
    };
    const Lufia2ExecutionResult result = Lufia2FieldTryVehicleTransition(
        &memory, &cpu, Child, &fixture);
    const int ok = result.flow == (Lufia2ExecutionFlow)expected_flow &&
        cpu.carry == expected_carry && fixture.attribute_reads ==
        (first_attribute == 6u ? 2u : 1u) &&
        fixture.updates == expected_updates &&
        (!expected_updates || fixture.update_script == expected_script) &&
        !fixture.bad_call && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x8eu && cpu.data_bank == 0x7eu &&
        Read(&bus, DP_PROBE_X) == 10u &&
        Read(&bus, DP_PROBE_Y) == (first_attribute == 6u ? 21u : 20u);
    if (!ok) {
        fprintf(stderr,
            "vehicle transition attrs=%u/%u map/xy=%u/%u,%u flow=%u carry=%u reads=%u updates=%u script=%u stack=%04x\n",
            first_attribute, second_attribute, saved_map, saved_x, saved_y,
            result.flow, cpu.carry, fixture.attribute_reads,
            fixture.updates, fixture.update_script, cpu.stack);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    const unsigned first_blocked = (unsigned)Run(5u, 6u, 7u, 10u, 21u,
        LUFIA2_EXECUTION_RETURNED, 0u, 0u, 0u);
    const unsigned second_blocked = (unsigned)Run(6u, 5u, 7u, 10u, 21u,
        LUFIA2_EXECUTION_RETURNED, 0u, 0u, 0u);
    const unsigned map_mismatch = (unsigned)Run(6u, 6u, 8u, 10u, 21u,
        LUFIA2_EXECUTION_RETURNED, 0u, 0u, 0u);
    const unsigned coordinate_mismatch = (unsigned)Run(6u, 6u, 7u, 10u, 20u,
        LUFIA2_EXECUTION_RETURNED, 0u, 0u, 0u);
    const unsigned accepted = (unsigned)Run(6u, 6u, 7u, 10u, 21u,
        LUFIA2_EXECUTION_RETURNED, 1u, 1u, 0x49u);
    if (first_blocked + second_blocked + map_mismatch + coordinate_mismatch +
        accepted != 5u) {
        fprintf(stderr, "field vehicle transition checks: %u/5 passed\n",
                first_blocked + second_blocked + map_mismatch +
                coordinate_mismatch + accepted);
        return 1;
    }
    printf("field vehicle transition checks: 5 passed (two $06 terrain gates, saved map/tile checks, $49 actor-update queue)\n");
    return 0;
}
