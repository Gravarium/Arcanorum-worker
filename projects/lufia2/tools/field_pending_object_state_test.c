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

static Lufia2CpuState Cpu(void) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    return cpu;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (uint8_t slot = 0u; slot < SLOT_COUNT; ++slot) {
        Write(&bus, WRAM_FIELD_PENDING_RECORD_X + slot, (uint8_t)(0x20u + slot));
        Write(&bus, WRAM_FIELD_PENDING_RECORD_Y + slot, (uint8_t)(0x80u + slot));
        Write(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD + slot, (uint8_t)(0x10u + slot));
        Write(&bus, WRAM_FIELD_MAP_RECORD_BYTE7 + slot, (uint8_t)(0xa0u + slot));
    }

    unsigned passed = 0u;
    for (uint8_t slot = 0u; slot < SLOT_COUNT; ++slot) {
        Lufia2CpuState cpu = Cpu();
        Write(&bus, DP_PROBE_X, (uint8_t)(0x20u + slot));
        Write(&bus, DP_PROBE_Y, (uint8_t)(0x80u + slot));
        const Lufia2ExecutionResult result =
            Lufia2FieldPendingObjectState(&memory, &cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x83fb9au ||
            cpu.x != (uint16_t)(0x10u + slot) || cpu.accumulator != (uint16_t)(0xa0u + slot) ||
            cpu.carry || cpu.stack != 0x1ff0u || cpu.program_bank != 0x83u ||
            cpu.data_bank != 0x7eu || !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
            fprintf(stderr,
                "pending state slot %u: flow=%u pc=$%06X X=$%04X A=$%04X C=%u S=$%04X\n",
                slot, result.flow, result.pc, cpu.x, cpu.accumulator, cpu.carry, cpu.stack);
            free(bus.bytes);
            return 1;
        }
        ++passed;
    }

    Lufia2CpuState cpu = Cpu();
    Write(&bus, DP_PROBE_X, 0x11u);
    Write(&bus, DP_PROBE_Y, 0x22u);
    const Lufia2ExecutionResult result =
        Lufia2FieldPendingObjectState(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x83fb9au ||
        cpu.x != SLOT_COUNT || !cpu.carry || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x83u || cpu.data_bank != 0x7eu ||
        !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
        fprintf(stderr,
            "pending state miss: flow=%u pc=$%06X X=%u A=$%04X C=%u S=$%04X\n",
            result.flow, result.pc, cpu.x, cpu.accumulator, cpu.carry, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    ++passed;
    free(bus.bytes);
    printf("pending-object state lookup: %u actual-source cases passed (48 slot-to-record joins and one miss)\n", passed);
    return 0;
}
