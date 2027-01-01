#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, LIST_OFFSET = 0x0100u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t failed;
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
    static const uint32_t expected_targets[] = {0x83fb51u, 0x80e722u, 0x80cbaeu};
    static const uint32_t expected_sites[] = {0x80eabfu, 0x80eadcu, 0x80eae0u};
    if (state->calls >= 3u || frame_size != 3u ||
        target != expected_targets[state->calls] ||
        site != expected_sites[state->calls]) {
        state->failed = 1u;
        return 0u;
    }
    if (state->calls == 0u)
        cpu->x = 0x21u;
    ++state->calls;
    cpu->program_bank = (uint8_t)(target >> 16);
    SimulateRtlFrame(state->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (uint16_t slot = 0u; slot < 0xffu; ++slot) {
        Write(&bus, WRAM_FIELD_PENDING_OBJECT_LIST_OFFSET, (uint8_t)LIST_OFFSET);
        Write(&bus, WRAM_FIELD_PENDING_OBJECT_LIST_OFFSET + 1u,
              (uint8_t)(LIST_OFFSET >> 8));
        Write(&bus, 0x7ef100u, (uint8_t)slot);
        Write(&bus, 0x7ef101u, 4u);
        Write(&bus, 0x7ef102u, 5u);
        Write(&bus, 0x7ef103u, 0xffu);

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x80u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        ChildState child = {.memory = &memory};
        const Lufia2ExecutionResult result =
            Lufia2FieldInitializePendingObjects(&memory, &cpu, Child, &child);
        const uint32_t expected_x = WRAM_FIELD_PENDING_RECORD_X + slot;
        const uint32_t expected_y = WRAM_FIELD_PENDING_RECORD_Y + slot;
        const uint32_t expected_flags = WRAM_FIELD_PENDING_RECORD_FLAGS + slot;
        const uint32_t expected_key = WRAM_FIELD_PENDING_OBJECT_RECORD + slot;
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80eae6u ||
            child.failed || child.calls != 3u ||
            Read(&bus, expected_x) != 4u || Read(&bus, expected_y) != 5u ||
            Read(&bus, expected_flags) != 0x80u || Read(&bus, expected_key) != 0x21u ||
            cpu.stack != 0x1ff0u || cpu.program_bank != 0x80u ||
            cpu.data_bank != 0x7eu || !cpu.accumulator_is_8_bit ||
            cpu.index_is_8_bit) {
            fprintf(stderr, "pending slot ID $%02X failed: result=%u/$%06X calls=%u\n",
                    (unsigned)slot, result.flow, result.pc, child.calls);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    printf("pending slot ID sweep: %u non-sentinel IDs passed ($00-$FE; direct indexed WRAM writes)\n",
           checks);
    free(bus.bytes);
    return 0;
}
