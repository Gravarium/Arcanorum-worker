#include "core/cpu_internal.h"
#include "core/snes_registers.h"
#include "lufia2/actor.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SENTINEL = 0x55u, LIST_OFFSET = 0x0100u };
typedef struct Bus { uint8_t *bytes; uint8_t multiply_a; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint32_t targets[4];
    uint32_t sites[4];
    uint16_t x[4];
    uint16_t y[4];
    uint8_t probe_x[2];
    uint8_t probe_y[2];
    unsigned calls;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if (address == SNES_WRMPYA) {
        bus->multiply_a = value;
    } else if (address == SNES_WRMPYB) {
        const uint16_t product = (uint16_t)bus->multiply_a * value;
        bus->bytes[SNES_RDMPYL] = (uint8_t)product;
        bus->bytes[SNES_RDMPYL + 1u] = (uint8_t)(product >> 8);
    }
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    if (state->calls >= 4u || frame_size != 3u) return 0u;
    const unsigned call = state->calls++;
    state->targets[call] = target;
    state->sites[call] = site;
    state->x[call] = cpu->x;
    state->y[call] = cpu->y;
    if (target == 0x83fb51u) {
        if (call >= 2u) return 0u;
        state->probe_x[call] = Read(state->memory->context, 0x8fu);
        state->probe_y[call] = Read(state->memory->context, 0x91u);
        cpu->program_bank = 0x83u;
        const Lufia2ExecutionResult probe =
            Lufia2FieldProbeObjectState(state->memory, cpu);
        if (probe.flow != LUFIA2_EXECUTION_RETURNED ||
            probe.pc != 0x83fb5eu)
            return 0u;
    } else if (target != 0x80e722u && target != 0x80cbaeu) {
        return 0u;
    }
    cpu->program_bank = (uint8_t)(target >> 16);
    SimulateRtlFrame(state->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u), .multiply_a = 0u};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    ChildState child = {.memory = &memory};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    /* Two synthetic cells resolve through tile attributes to keys $21/$2E. */
    Write(&bus, WRAM_FIELD_SECTION_WIDTH, 16u);
    Write(&bus, WRAM_FIELD_LAYER_TABLE_OFFSET, 0u);
    Write(&bus, WRAM_FIELD_LAYER_TABLE_OFFSET + 1u, 0u);
    Write(&bus, WRAM_FIELD_LAYER_CELL_BASE, 0u);
    Write(&bus, WRAM_FIELD_LAYER_CELL_BASE + 1u, 0u);
    Write(&bus, WRAM_FIELD_METATILE_ATTRIBUTE_BASE, 0x00u);
    Write(&bus, WRAM_FIELD_METATILE_ATTRIBUTE_BASE + 1u, 0xd0u);
    const uint16_t cell_offsets[] = {(uint16_t)((5u * 16u + 4u) * 2u),
                                     (uint16_t)((8u * 16u + 7u) * 2u)};
    const uint8_t map_keys[] = {0x21u, 0x2eu};
    for (unsigned n = 0u; n < 2u; ++n) {
        const uint16_t tile_id = (uint16_t)(0x120u + n);
        Write(&bus, 0x7f0000u + cell_offsets[n], (uint8_t)tile_id);
        Write(&bus, 0x7f0000u + cell_offsets[n] + 1u, (uint8_t)(tile_id >> 8));
        Write(&bus, 0x7fd000u + tile_id, map_keys[n]);
    }

    Write(&bus, WRAM_FIELD_PENDING_OBJECT_LIST_OFFSET, (uint8_t)LIST_OFFSET);
    Write(&bus, WRAM_FIELD_PENDING_OBJECT_LIST_OFFSET + 1u, (uint8_t)(LIST_OFFSET >> 8));
    Write(&bus, 0x7ef100u, 2u);
    Write(&bus, 0x7ef101u, 4u);
    Write(&bus, 0x7ef102u, 5u);
    Write(&bus, 0x7ef103u, 47u);
    Write(&bus, 0x7ef104u, 7u);
    Write(&bus, 0x7ef105u, 8u);
    Write(&bus, 0x7ef106u, 0xffu);
    for (uint16_t slot = 0u; slot < WRAM_FIELD_PENDING_RECORD_X_COUNT; ++slot) {
        Write(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD + slot, SENTINEL);
        Write(&bus, WRAM_FIELD_PENDING_RECORD_X + slot, SENTINEL);
        Write(&bus, WRAM_FIELD_PENDING_RECORD_Y + slot, SENTINEL);
        Write(&bus, WRAM_FIELD_PENDING_RECORD_FLAGS + slot, SENTINEL);
    }

    const Lufia2ExecutionResult result =
        Lufia2FieldInitializePendingObjects(&memory, &cpu, Child, &child);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80eae6u &&
        child.calls == 4u && child.targets[0] == 0x83fb51u &&
        child.targets[1] == 0x83fb51u && child.targets[2] == 0x80e722u &&
        child.targets[3] == 0x80cbaeu && child.sites[0] == 0x80eabfu &&
        child.sites[1] == 0x80eabfu && child.sites[2] == 0x80eadcu &&
        child.sites[3] == 0x80eae0u && child.probe_x[0] == 4u &&
        child.probe_y[0] == 5u && child.probe_x[1] == 7u && child.probe_y[1] == 8u &&
        child.x[2] == 0u && child.y[2] == 4u && child.x[3] == 0u && child.y[3] == 4u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    unsigned checks = 1u;
    const uint8_t slots[] = {2u, 47u};
    const uint8_t xs[] = {4u, 7u};
    const uint8_t ys[] = {5u, 8u};
    const uint8_t keys[] = {0x21u, 0x2eu};
    for (unsigned n = 0u; n < 2u; ++n) {
        const uint8_t slot = slots[n];
        if (Read(&bus, WRAM_FIELD_PENDING_RECORD_X + slot) != xs[n] ||
            Read(&bus, WRAM_FIELD_PENDING_RECORD_Y + slot) != ys[n] ||
            Read(&bus, WRAM_FIELD_PENDING_RECORD_FLAGS + slot) != 0x80u ||
            Read(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD + slot) != keys[n])
            ok = 0;
        ++checks;
    }
    for (uint16_t slot = 0u; slot < WRAM_FIELD_PENDING_RECORD_X_COUNT; ++slot) {
        if (slot != 2u && slot != 47u &&
            (Read(&bus, WRAM_FIELD_PENDING_RECORD_X + slot) != 0xffu ||
             Read(&bus, WRAM_FIELD_PENDING_RECORD_Y + slot) != 0xffu ||
             Read(&bus, WRAM_FIELD_PENDING_RECORD_FLAGS + slot) != 0u ||
             Read(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD + slot) != SENTINEL))
            ok = 0;
        ++checks;
    }
    if (!ok) {
        fprintf(stderr,
            "pending record init: flow=%u pc=$%06X calls=%u targets=$%06X/$%06X/$%06X/$%06X sites=$%06X/$%06X/$%06X/$%06X\n",
            result.flow, result.pc, child.calls, child.targets[0], child.targets[1],
            child.targets[2], child.targets[3], child.sites[0], child.sites[1],
            child.sites[2], child.sites[3]);
        free(bus.bytes);
        return 1;
    }
    printf("pending initializer records: %u checks passed (actual map-cell probes, 3-byte stride, slot IDs 2/47, $FF sentinel, event/timer children)\n",
           checks);
    free(bus.bytes);
    return 0;
}
