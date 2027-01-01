#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SENTINEL = 0x55u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint32_t targets[2];
    uint16_t x[2];
    uint16_t y[2];
    unsigned calls;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (state->calls >= 2u || frame_size != 3u) return 0u;
    state->targets[state->calls] = target;
    state->x[state->calls] = cpu->x;
    state->y[state->calls] = cpu->y;
    ++state->calls;
    cpu->program_bank = (uint8_t)(target >> 16);
    SimulateRtlFrame(state->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    ChildState child = {.memory = &memory};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    Write(&bus, WRAM_FIELD_PENDING_OBJECT_LIST_OFFSET, 0u);
    Write(&bus, WRAM_FIELD_PENDING_OBJECT_LIST_OFFSET + 1u, 0u);
    Write(&bus, 0x7ef000u, 0xffu); /* empty 3-byte record list */
    for (uint16_t i = 0u; i < WRAM_FIELD_PENDING_OBJECT_TILES_COUNT * 4u; ++i)
        Write(&bus, WRAM_FIELD_PENDING_OBJECT_TILES + i, SENTINEL);
    for (uint16_t i = 0u; i < WRAM_FIELD_PENDING_RECORD_X_COUNT; ++i) {
        Write(&bus, WRAM_FIELD_PENDING_RECORD_X + i, SENTINEL);
        Write(&bus, WRAM_FIELD_PENDING_RECORD_Y + i, SENTINEL);
        Write(&bus, WRAM_FIELD_PENDING_RECORD_FLAGS + i, SENTINEL);
        Write(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD + i, SENTINEL);
    }

    const Lufia2ExecutionResult result =
        Lufia2FieldInitializePendingObjects(&memory, &cpu, Child, &child);
    unsigned checks = 0u;
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80eae6u &&
        child.calls == 2u && child.targets[0] == 0x80e722u &&
        child.targets[1] == 0x80cbaeu && child.x[0] == 0u && child.y[0] == 4u &&
        child.x[1] == 0u && child.y[1] == 4u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr,
            "pending initializer return: flow=%u pc=$%06X calls=%u targets=$%06X/$%06X XY=$%04X,$%04X/$%04X,$%04X S=$%04X PB=$%02X DB=$%02X\n",
            result.flow, result.pc, child.calls, child.targets[0], child.targets[1],
            child.x[0], child.y[0], child.x[1], child.y[1], cpu.stack,
            cpu.program_bank, cpu.data_bank);
        free(bus.bytes);
        return 1;
    }
    ++checks;

    for (uint16_t i = 0u; i < WRAM_FIELD_PENDING_OBJECT_TILES_COUNT * 4u; ++i) {
        if (Read(&bus, WRAM_FIELD_PENDING_OBJECT_TILES + i) != 0u) {
            fprintf(stderr, "tile byte %u: got $%02X expected 0\n", i,
                    Read(&bus, WRAM_FIELD_PENDING_OBJECT_TILES + i));
            ok = 0;
        }
        ++checks;
    }
    for (uint16_t i = 0u; i < WRAM_FIELD_PENDING_RECORD_X_COUNT; ++i) {
        const uint8_t expected_coordinate = 0xffu;
        const uint8_t expected_flag = 0u;
        if (Read(&bus, WRAM_FIELD_PENDING_RECORD_X + i) != expected_coordinate ||
            Read(&bus, WRAM_FIELD_PENDING_RECORD_Y + i) != expected_coordinate ||
            Read(&bus, WRAM_FIELD_PENDING_RECORD_FLAGS + i) != expected_flag ||
            Read(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD + i) != SENTINEL) {
            fprintf(stderr,
                "slot byte %u: X=$%02X Y=$%02X flag=$%02X record=$%02X expected X/Y=$%02X flag=$%02X record=$%02X\n",
                i, Read(&bus, WRAM_FIELD_PENDING_RECORD_X + i),
                Read(&bus, WRAM_FIELD_PENDING_RECORD_Y + i),
                Read(&bus, WRAM_FIELD_PENDING_RECORD_FLAGS + i),
                Read(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD + i), expected_coordinate,
                expected_flag, SENTINEL);
            ok = 0;
        }
        ++checks;
    }
    if (!ok) {
        fprintf(stderr, "pending initializer clear contents: failed after %u byte checks\n", checks);
        free(bus.bytes);
        return 1;
    }
    printf("pending initializer clear: %u actual-source checks passed (tile bytes cleared; all 48 pending coordinates/flags reset; pending-record IDs untouched)\n",
           checks);
    free(bus.bytes);
    return 0;
}
