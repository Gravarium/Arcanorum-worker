#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, DP_SPAN = 0x9a };

typedef struct Bus {
    uint8_t *bytes;
} Bus;

typedef struct CellSequence {
    const Lufia2Memory *memory;
    uint8_t values[3];
    uint8_t indices[3];
    uint8_t count;
    uint8_t calls;
    uint8_t bad_call;
} CellSequence;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t CellChild(void *context, Lufia2CpuState *cpu,
                         uint32_t target, uint32_t site, uint8_t frame_size) {
    CellSequence *sequence = context;
    (void)site;
    if (target != 0x83f9adu || frame_size != 2u ||
        sequence->calls >= sequence->count) {
        sequence->bad_call = 1u;
        return 0u;
    }
    const uint8_t index = sequence->indices[sequence->calls];
    const uint8_t attribute = sequence->values[sequence->calls++];
    cpu->x = index;
    cpu->accumulator = attribute;
    cpu->zero = cpu->accumulator == 0u;
    cpu->negative = (uint8_t)(cpu->accumulator >> 7);
    SimulateRtsFrame(sequence->memory, cpu);
    return 1u;
}

static int Run(uint8_t direction, uint8_t span, uint8_t x, uint8_t y,
               const uint8_t *attributes, const uint8_t *indices,
               uint8_t plane1_attribute, uint8_t expected_calls,
               uint8_t expected_x, uint8_t expected_y, uint8_t expected_a) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, DP_PROBE_X, x);
    Write(&bus, DP_PROBE_Y, y);
    Write(&bus, DP_SPAN, span);
    CellSequence sequence = {.memory = &memory, .count = expected_calls};
    for (uint8_t i = 0u; i < expected_calls; ++i) {
        sequence.values[i] = attributes[i];
        sequence.indices[i] = indices[i];
        Write(&bus, WRAM_FIELD_MAP_ATTRIBUTES + indices[i], attributes[i]);
    }
    if (plane1_attribute != 0u)
        Write(&bus, WRAM_FIELD_MAP_ATTRIBUTES + indices[0] + 1u,
            plane1_attribute);

    Lufia2ExecutionResult result;
    if (direction == 0u)
        result = Lufia2FieldProbeDownCollision(
            &memory, &cpu, CellChild, &sequence);
    else if (direction == 1u)
        result = Lufia2FieldProbeLeftCollision(
            &memory, &cpu, CellChild, &sequence);
    else if (direction == 2u)
        result = Lufia2FieldProbeRightCollision(
            &memory, &cpu, CellChild, &sequence);
    else
        result = Lufia2FieldProbeUpCollision(
            &memory, &cpu, CellChild, &sequence);

    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        sequence.calls == expected_calls && !sequence.bad_call &&
        Read(&bus, DP_PROBE_X) == expected_x &&
        Read(&bus, DP_PROBE_Y) == expected_y &&
        (uint8_t)cpu.accumulator == expected_a &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x83u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr,
            "field collision dir=%u span=%u: flow=%u calls=%u xy=%u,%u A=$%02X pc=$%06X\n",
            direction, span, result.flow, sequence.calls,
            Read(&bus, DP_PROBE_X), Read(&bus, DP_PROBE_Y),
            (uint8_t)cpu.accumulator, result.pc);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned passed = 0u;
    const uint8_t down_plane1[] = {0u, 0x80u};
    const uint8_t down_short[] = {0u};
    const uint8_t down_hit[] = {0x01u};
    const uint8_t one_cell[] = {0u};
    const uint8_t two_cells[] = {0u, 1u};
    const uint8_t left_clear[] = {0u, 0x08u};
    const uint8_t left_hit[] = {0x20u};
    const uint8_t right_clear[] = {0u};
    const uint8_t right_hit[] = {0x80u};
    const uint8_t up_clear[] = {0u, 0u};
    const uint8_t up_hit[] = {0x10u};
    const uint8_t up_prior_hit[] = {0u, 0x08u};
    passed += (unsigned)Run(0u, 1u, 4u, 5u, down_short, one_cell,
        0u, 1u, 4u, 6u, 0u);
    passed += (unsigned)Run(0u, 1u, 4u, 5u, down_hit, one_cell,
        0u, 1u, 4u, 6u, 0x01u);
    passed += (unsigned)Run(0u, 2u, 4u, 5u, down_plane1, one_cell,
        0x80u, 1u, 4u, 6u, 0x80u);
    passed += (unsigned)Run(1u, 1u, 5u, 5u, left_clear, two_cells,
        0u, 2u, 4u, 5u, 0x08u);
    passed += (unsigned)Run(1u, 1u, 5u, 5u, left_hit, one_cell,
        0u, 1u, 5u, 5u, 0x20u);
    passed += (unsigned)Run(2u, 1u, 5u, 5u, right_clear, one_cell,
        0u, 1u, 6u, 5u, 0u);
    passed += (unsigned)Run(2u, 2u, 5u, 5u, right_hit, one_cell,
        0u, 1u, 7u, 5u, 0x80u);
    passed += (unsigned)Run(3u, 1u, 5u, 5u, up_clear, two_cells,
        0u, 2u, 5u, 4u, 0u);
    passed += (unsigned)Run(3u, 1u, 5u, 5u, up_hit, one_cell,
        0u, 1u, 5u, 5u, 0x10u);
    passed += (unsigned)Run(3u, 1u, 5u, 5u, up_prior_hit, two_cells,
        0u, 2u, 5u, 4u, 0x08u);
    if (passed != 10u) {
        fprintf(stderr, "field direction collision checks: %u/10 passed\n", passed);
        return 1;
    }
    printf("field direction collision checks: 10 passed (direction masks, probe steps, span-2 planes, early gates, CPU restore)\n");
    return 0;
}
