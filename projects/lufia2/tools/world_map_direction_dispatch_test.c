#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    TABLE = 0x8698a6u,
    POSITION_X = 0x8611e8u,
    POSITION_Y = 0x8611eau,
    INPUT_DIRECTION = 0x47u,
    INPUT_DIRECTION_FLAG = 0x54u
};
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint32_t expected_target;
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
    if (child->calls != 0u || target != child->expected_target ||
        site != 0x869881u || frame_size != 2u)
        child->bad = 1u;
    ++child->calls;
    cpu->carry = 1u;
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
        Set16(&bus, TABLE + direction * 2u,
              (uint16_t)(0x9000u + direction * 0x20u));

    unsigned passed = 0u;
    for (unsigned input = 0u; input <= 0xffu; ++input) {
        bus.bytes[POSITION_X] = 8u;
        bus.bytes[POSITION_X + 1u] = 0u;
        bus.bytes[POSITION_Y] = 8u;
        bus.bytes[POSITION_Y + 1u] = 0u;
        bus.bytes[0x8611deu] = 0u;
        bus.bytes[0x8609e0u] = 0u;
        bus.bytes[0x8609e1u] = 0u;
        bus.bytes[0x86123fu] = 0u;
        bus.bytes[0x86057cu] = 0u;
        bus.bytes[0x46u] = 0u;
        bus.bytes[INPUT_DIRECTION] = (uint8_t)input;
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x86u;
        cpu.data_bank = 0x86u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        const uint8_t direction = (uint8_t)(input & 0x0fu);
        const uint32_t target = 0x860000u | (uint16_t)(0x9000u + direction * 0x20u);
        ChildState child = {&memory, target, 0u, 0u};
        const Lufia2ExecutionResult result = Lufia2WorldMapReadPlayerInput(
            &memory, &cpu, Child, &child);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x8698a5u ||
            child.calls != 1u || child.bad || bus.bytes[INPUT_DIRECTION_FLAG] != 0u ||
            cpu.stack != 0x1ff0u || cpu.data_bank != 0x86u ||
            !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
            fprintf(stderr,
                "input $%02X: flow=%u pc=$%06X calls=%u target=$%06X expected=$%06X flag=$%02X\n",
                input, (unsigned)result.flow, (unsigned)result.pc, child.calls,
                target, child.expected_target, bus.bytes[INPUT_DIRECTION_FLAG]);
            free(bus.bytes);
            return 1;
        }
        ++passed;
    }
    free(bus.bytes);
    printf("world-map direction dispatch checks: %u passed (16-entry table, full input byte)\n",
           passed);
    return 0;
}
