#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    POSITION_X = 0x8611e8u,
    POSITION_Y = 0x8611eau,
    WORLD_MAP_MODE = 0x8611deu,
    TARGET_STATE = 0x8609e0u,
    TARGET_PENDING = 0x8609e1u,
    WORLD_SCENE_ACTIVE = 0x86123fu,
    WORLD_MOVEMENT_ENABLED = 0x86057cu,
    DIRECTION_TABLE = 0x8698a6u,
    INPUT_FIRST = 0x46u,
    INPUT_SECOND = 0x47u,
    INPUT_DIRECTION_FLAG = 0x54u
};
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint8_t first_input;
    uint8_t second_input;
    unsigned calls;
    uint8_t bad;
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
    const uint8_t class_gate = (child->first_input & 0xa0u) != 0u;
    if (frame_size != 2u) child->bad = 1u;
    if (child->calls == 0u && class_gate) {
        if (target != 0x869a71u || site != 0x8697e5u)
            child->bad = 1u;
        cpu->accumulator = 0x30u;
        cpu->carry = 0u;
    } else {
        const uint8_t direction = (uint8_t)(child->second_input & 0x0fu);
        const uint32_t expected = 0x860000u |
            (uint16_t)(0x9000u + direction * 0x20u);
        if (target != expected || site != 0x869881u ||
            (class_gate && child->calls != 1u) ||
            (!class_gate && child->calls != 0u))
            child->bad = 1u;
        cpu->carry = 1u;
    }
    ++child->calls;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->decimal = 0u;
    SimulateRtsFrame(child->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned direction = 0u; direction < 16u; ++direction)
        Set16(&bus, DIRECTION_TABLE + direction * 2u,
              (uint16_t)(0x9000u + direction * 0x20u));
    unsigned passed = 0u;
    for (unsigned first = 0u; first <= 0xffu; ++first) {
        for (unsigned second = 0u; second <= 0xffu; ++second) {
            bus.bytes[POSITION_X] = 8u;
            bus.bytes[POSITION_X + 1u] = 0u;
            bus.bytes[POSITION_Y] = 8u;
            bus.bytes[POSITION_Y + 1u] = 0u;
            bus.bytes[WORLD_MAP_MODE] = 0u;
            bus.bytes[TARGET_STATE] = 1u;
            bus.bytes[TARGET_PENDING] = 0u;
            bus.bytes[WORLD_SCENE_ACTIVE] = 0u;
            bus.bytes[WORLD_MOVEMENT_ENABLED] = 0u;
            bus.bytes[INPUT_FIRST] = (uint8_t)first;
            bus.bytes[INPUT_SECOND] = (uint8_t)second;
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x86u;
            cpu.data_bank = 0x86u;
            cpu.stack = 0x1ff0u;
            cpu.accumulator_is_8_bit = 1u;
            cpu.index_is_8_bit = 0u;
            ChildState child = {&memory, (uint8_t)first,
                                (uint8_t)second, 0u, 0u};
            const Lufia2ExecutionResult result = Lufia2WorldMapReadPlayerInput(
                &memory, &cpu, Child, &child);
            const uint8_t class_gate = ((first & 0xa0u) != 0u);
            const unsigned expected_calls = class_gate ? 2u : 1u;
            if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                result.pc != 0x8698a5u || child.calls != expected_calls ||
                child.bad || bus.bytes[INPUT_DIRECTION_FLAG] != 0u ||
                cpu.stack != 0x1ff0u || cpu.data_bank != 0x86u ||
                !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
                fprintf(stderr,
                    "first=$%02X second=$%02X: flow=%u pc=$%06X calls=%u expected=%u bad=%u\n",
                    first, second, (unsigned)result.flow, (unsigned)result.pc,
                    child.calls, expected_calls, child.bad);
                free(bus.bytes);
                return 1;
            }
            ++passed;
        }
    }
    free(bus.bytes);
    printf("world-map target-state-1 input checks: %u passed (all paired input bytes)\n",
           passed);
    return 0;
}
