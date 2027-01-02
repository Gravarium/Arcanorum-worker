#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    ACTIVE_OBJECT = 0x8611e7u,
    VEHICLE_KIND = 0x8609e0u,
    VEHICLE_ACTIVE = 0x8609e1u,
    VEHICLE_PHASE = 0x86123fu,
    VEHICLE_SONGS = 0x86a410u,
    PLAYER_OBJECT_BASE = 0x0300u,
    PLAYER_Y_FIELD = 0x0305u
};

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint8_t expected_song;
    unsigned calls;
    uint8_t bad_call;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] |
        (uint16_t)((uint16_t)bus->bytes[address + 1u] << 8));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    if (frame_size != 2u) child->bad_call = 1u;
    if (child->calls == 0u) {
        if (target != 0x86e709u || site != 0x86a1c8u)
            child->bad_call = 1u;
        cpu->x = PLAYER_OBJECT_BASE;
    } else if (child->calls == 1u) {
        if (target != 0x86d35du || site != 0x86a1e8u ||
            !cpu->accumulator_is_8_bit || (cpu->accumulator & 0xffu) != child->expected_song ||
            cpu->index_is_8_bit)
            child->bad_call = 1u;
    } else {
        child->bad_call = 1u;
        return 0u;
    }
    ++child->calls;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->decimal = 0u;
    SimulateRtsFrame(child->memory, cpu);
    return 1u;
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t vehicle_kind, uint8_t song) {
    bus->bytes[ACTIVE_OBJECT] = 0x44u;
    bus->bytes[ACTIVE_OBJECT + 1u] = 0x01u;
    bus->bytes[VEHICLE_KIND] = vehicle_kind;
    bus->bytes[VEHICLE_SONGS + vehicle_kind] = song;
    bus->bytes[VEHICLE_PHASE] = 0xacu;
    bus->bytes[VEHICLE_ACTIVE] = 0u;
    bus->bytes[PLAYER_Y_FIELD] = 0x12u;
    bus->bytes[PLAYER_Y_FIELD + 1u] = 0x34u;
    ChildState child = {memory, song, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapActivateVehicle(
        memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x86a1ebu && child.calls == 2u && !child.bad_call &&
        bus->bytes[ACTIVE_OBJECT] == 1u && bus->bytes[VEHICLE_ACTIVE] == 0xffu &&
        bus->bytes[VEHICLE_PHASE] == 0u && Read16(bus, PLAYER_Y_FIELD) == 0xffffu &&
        (cpu.accumulator & 0xffu) == song && cpu.x == vehicle_kind &&
        cpu.y == 0x00ffu && cpu.data_bank == 0x86u && cpu.stack == 0x1ff0u &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr, "vehicle kind=%u song=$%02X: flow=%u pc=$%06X ptr=$%02X veh=$%02X phase=$%02X Yfield=$%04X A=$%04X X=$%04X Y=$%04X DB=$%02X S=$%04X M=%u Xw=%u calls=%u bad=%u\n",
                vehicle_kind, song, (unsigned)result.flow, (unsigned)result.pc,
                bus->bytes[ACTIVE_OBJECT], bus->bytes[VEHICLE_ACTIVE],
                bus->bytes[VEHICLE_PHASE], Read16(bus, PLAYER_Y_FIELD),
                cpu.accumulator, cpu.x, cpu.y, cpu.data_bank, cpu.stack,
                cpu.accumulator_is_8_bit, cpu.index_is_8_bit,
                child.calls, child.bad_call);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned kind = 0u; kind <= 0xffu; ++kind) {
        const uint8_t song = (uint8_t)(kind ^ 0xa5u);
        if (!RunCase(&bus, &memory, (uint8_t)kind, song)) {
            fprintf(stderr, "world-map vehicle activation checks: %u/256 passed\n", checks);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    printf("world-map vehicle activation checks: %u passed (all byte selectors)\n", checks);
    free(bus.bytes);
    return 0;
}
