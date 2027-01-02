#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    PLAYER_OBJECT = 0x8611e5u,
    ACTIVE_OBJECT = 0x8611e7u,
    VEHICLE_ACTIVE = 0x8609e1u,
    MOVE_PHASE = 0x8611e3u,
    RETURN_OBJECT = 0x861486u,
    OBJECT_X = 0x02u,
    OBJECT_Y = 0x05u,
    OBJECT_POSE = 0x0fu,
    OBJECT_ANIMATION = 0x10u
};

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint16_t object_base;
    uint8_t animation;
    unsigned calls;
    uint8_t bad_call;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Set16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    if (frame_size != 2u) child->bad_call = 1u;
    switch (child->calls) {
    case 0u:
        if (target != 0x86e709u || site != 0x86a1f2u)
            child->bad_call = 1u;
        cpu->x = child->object_base;
        break;
    case 1u:
        if (target != 0x86e0b9u || site != 0x86a206u ||
            (cpu->accumulator & 0xffu) != child->animation)
            child->bad_call = 1u;
        break;
    case 2u:
        if (target != 0x86a2c6u || site != 0x86a209u)
            child->bad_call = 1u;
        break;
    case 3u:
        if (target != 0x86d35du || site != 0x86a214u ||
            (cpu->accumulator & 0xffu) != 0u)
            child->bad_call = 1u;
        break;
    default:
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

static int RunCase(Bus *bus, const Lufia2Memory *memory, uint16_t object_base,
                   uint8_t player_id, uint16_t saved_x, uint16_t saved_y,
                   uint8_t saved_pose, uint8_t animation) {
    bus->bytes[PLAYER_OBJECT] = player_id;
    bus->bytes[ACTIVE_OBJECT] = 0x99u;
    bus->bytes[ACTIVE_OBJECT + 1u] = 0xabu;
    bus->bytes[VEHICLE_ACTIVE] = 0xffu;
    bus->bytes[MOVE_PHASE] = 0x55u;
    Set16(bus, RETURN_OBJECT + OBJECT_X, saved_x);
    Set16(bus, RETURN_OBJECT + OBJECT_Y, saved_y);
    bus->bytes[RETURN_OBJECT + OBJECT_POSE] = saved_pose;
    bus->bytes[object_base + OBJECT_ANIMATION] = animation;
    ChildState child = {memory, object_base, animation, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapRestorePlayerObject(
        memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x86a217u && child.calls == 4u && !child.bad_call &&
        bus->bytes[ACTIVE_OBJECT] == player_id && bus->bytes[ACTIVE_OBJECT + 1u] == 0xabu &&
        bus->bytes[object_base + OBJECT_X] == (uint8_t)saved_x &&
        bus->bytes[object_base + OBJECT_X + 1u] == (uint8_t)(saved_x >> 8) &&
        bus->bytes[object_base + OBJECT_Y] == (uint8_t)saved_y &&
        bus->bytes[object_base + OBJECT_Y + 1u] == (uint8_t)(saved_y >> 8) &&
        bus->bytes[object_base + OBJECT_POSE] == saved_pose &&
        bus->bytes[VEHICLE_ACTIVE] == 0u && bus->bytes[MOVE_PHASE] == 0u &&
        (cpu.accumulator & 0xffu) == 0u && cpu.data_bank == 0x86u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr, "restore obj=$%04X: flow=%u pc=$%06X selector=$%02X Y=$%02X/$%02X pose=$%02X vehicle=$%02X phase=$%02X calls=%u bad=%u\n",
                object_base, (unsigned)result.flow, (unsigned)result.pc,
                bus->bytes[ACTIVE_OBJECT], bus->bytes[object_base + OBJECT_Y],
                bus->bytes[object_base + OBJECT_Y + 1u],
                bus->bytes[object_base + OBJECT_POSE], bus->bytes[VEHICLE_ACTIVE],
                bus->bytes[MOVE_PHASE], child.calls, child.bad_call);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned value = 0u; value <= 0xffffu; ++value) {
        const uint16_t x = (uint16_t)value;
        const uint16_t y = (uint16_t)(value ^ 0xa55au);
        const uint8_t player_id = (uint8_t)(value >> 8);
        const uint8_t pose = (uint8_t)value;
        const uint8_t animation = (uint8_t)(value >> 8);
        if (!RunCase(&bus, &memory, 0x0300u, player_id, x, y, pose, animation)) {
            fprintf(stderr, "world-map vehicle restore checks: %u/65536 passed\n", checks);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    printf("world-map vehicle restore checks: %u passed (all word values and byte fields)\n",
           checks);
    free(bus.bytes);
    return 0;
}
