#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/dp_scratch.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SLOT_COUNT = 48 };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    for (uint8_t slot = 0u; slot < SLOT_COUNT; ++slot) {
        Write(&bus, WRAM_FIELD_PENDING_RECORD_X + slot, (uint8_t)(0x40u + slot));
        Write(&bus, WRAM_FIELD_PENDING_RECORD_Y + slot, (uint8_t)(0x80u + slot));
    }
    unsigned passed = 0u;
    for (uint8_t slot = 0u; slot < SLOT_COUNT; ++slot) {
        Write(&bus, DP_PROBE_X, (uint8_t)(0x40u + slot));
        Write(&bus, DP_PROBE_Y, (uint8_t)(0x80u + slot));
        const Lufia2ExecutionResult result =
            Lufia2FieldFindPendingObject(&memory, &cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x83fbbcu ||
            cpu.x != slot || cpu.carry || cpu.stack != 0x1ff0u ||
            cpu.program_bank != 0x83u || cpu.data_bank != 0x7eu ||
            !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
            fprintf(stderr, "pending slot %u: flow=%u pc=$%06X X=%u C=%u S=$%04X\n",
                    slot, result.flow, result.pc, cpu.x, cpu.carry, cpu.stack);
            free(bus.bytes);
            return 1;
        }
        ++passed;
    }

    /* The first matching slot wins when later entries duplicate its key. */
    Write(&bus, WRAM_FIELD_PENDING_RECORD_X + 47u, 0x12u);
    Write(&bus, WRAM_FIELD_PENDING_RECORD_Y + 47u, 0x34u);
    Write(&bus, WRAM_FIELD_PENDING_RECORD_X + 3u, 0x12u);
    Write(&bus, WRAM_FIELD_PENDING_RECORD_Y + 3u, 0x34u);
    Write(&bus, DP_PROBE_X, 0x12u);
    Write(&bus, DP_PROBE_Y, 0x34u);
    Lufia2ExecutionResult result = Lufia2FieldFindPendingObject(&memory, &cpu);
    const int first_match = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x83fbbcu && cpu.x == 3u && !cpu.carry;
    if (!first_match) {
        fprintf(stderr, "duplicate key: flow=%u pc=$%06X X=%u C=%u\n",
                result.flow, result.pc, cpu.x, cpu.carry);
        free(bus.bytes);
        return 1;
    }
    ++passed;

    Write(&bus, DP_PROBE_X, 0x11u);
    Write(&bus, DP_PROBE_Y, 0x22u);
    result = Lufia2FieldFindPendingObject(&memory, &cpu);
    const int missing = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x83fbbau && cpu.x == SLOT_COUNT && cpu.carry &&
        cpu.accumulator == 0u;
    if (!missing) {
        fprintf(stderr, "missing key: flow=%u pc=$%06X X=%u C=%u A=$%04X\n",
                result.flow, result.pc, cpu.x, cpu.carry, cpu.accumulator);
        free(bus.bytes);
        return 1;
    }
    ++passed;
    free(bus.bytes);
    printf("pending-object search: %u actual-source cases passed (48 slots, first duplicate, full miss)\n", passed);
    return 0;
}
