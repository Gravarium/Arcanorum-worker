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
    RESOURCE_ID = 0x8609eau,
    INPUT_FIRST = 0x46u,
    INPUT_SECOND = 0x47u,
    HEADING_TABLE = 0x869a51u
};
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint8_t input;
    uint8_t tile_class;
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
    uint8_t carry = 0u;
    uint8_t expected = 0u;
    if (frame_size != 2u) child->bad = 1u;
    switch (child->calls) {
    case 0u:
        expected = (child->input & 0x90u) != 0u;
        if (expected && (target != 0x869eddu || site != 0x869796u))
            child->bad = 1u;
        else if (!expected && (target != 0x86994cu || site != 0x8697b3u))
            child->bad = 1u;
        if (expected) carry = 1u;
        else cpu->carry = 1u;
        break;
    case 1u:
        if (target != 0x869a71u || site != 0x86979bu) {
            child->bad = 1u;
        }
        cpu->accumulator = child->tile_class;
        break;
    case 2u:
        if (child->tile_class == 0x30u) {
            if (target != 0x86d35du || site != 0x8697acu ||
                (cpu->accumulator & 0xffu) != 0x12u)
                child->bad = 1u;
        } else if (child->tile_class == 0x40u) {
            if (target != 0x86994cu || site != 0x8697b3u)
                child->bad = 1u;
        } else if (target != 0x86a0b9u || site != 0x8697a6u) {
            child->bad = 1u;
        }
        break;
    case 3u:
        if (child->tile_class != 0x30u || target != 0x86a0c6u ||
            site != 0x8697afu)
            child->bad = 1u;
        break;
    default:
        child->bad = 1u;
        return 0u;
    }
    ++child->calls;
    cpu->carry = carry;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->decimal = 0u;
    SimulateRtsFrame(child->memory, cpu);
    return 1u;
}

static uint8_t ExpectedCalls(uint8_t input, uint8_t tile_class) {
    if ((input & 0x90u) == 0u) return 1u;
    if (tile_class == 0x30u) return 4u;
    if (tile_class == 0x40u) return 3u;
    return 3u;
}

static uint32_t ExpectedPc(uint8_t input, uint8_t tile_class) {
    if ((input & 0x90u) == 0u || tile_class == 0x40u) return 0x8697c5u;
    if (tile_class == 0x30u) return 0x8697b2u;
    return 0x8697a9u;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned direction = 0u; direction < 16u; ++direction)
        Set16(&bus, HEADING_TABLE + direction * 2u, 0xffffu);
    unsigned passed = 0u;
    for (unsigned input = 0u; input <= 0xffu; ++input) {
        for (unsigned tile_class = 0u; tile_class <= 0xffu; ++tile_class) {
            bus.bytes[POSITION_X] = 8u;
            bus.bytes[POSITION_X + 1u] = 0u;
            bus.bytes[POSITION_Y] = 8u;
            bus.bytes[POSITION_Y + 1u] = 0u;
            bus.bytes[WORLD_MAP_MODE] = 1u;
            bus.bytes[RESOURCE_ID] = 0u;
            bus.bytes[INPUT_FIRST] = (uint8_t)input;
            bus.bytes[INPUT_SECOND] = 0u;
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x86u;
            cpu.data_bank = 0x86u;
            cpu.stack = 0x1ff0u;
            cpu.accumulator_is_8_bit = 1u;
            cpu.index_is_8_bit = 0u;
            ChildState child = {&memory, (uint8_t)input,
                                (uint8_t)tile_class, 0u, 0u};
            const Lufia2ExecutionResult result = Lufia2WorldMapReadPlayerInput(
                &memory, &cpu, Child, &child);
            const uint8_t action = ((input & 0x90u) != 0u);
            const unsigned expected_calls = ExpectedCalls((uint8_t)input,
                                                          (uint8_t)tile_class);
            if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                result.pc != ExpectedPc((uint8_t)input, (uint8_t)tile_class) ||
                child.calls != expected_calls || child.bad ||
                cpu.stack != 0x1ff0u || cpu.data_bank != 0x86u ||
                !cpu.accumulator_is_8_bit || cpu.index_is_8_bit ||
                (action && tile_class == 0x40u && child.calls < 3u)) {
                fprintf(stderr,
                    "input=$%02X class=$%02X: flow=%u pc=$%06X calls=%u expected=%u bad=%u\n",
                    input, tile_class, (unsigned)result.flow, (unsigned)result.pc,
                    child.calls, expected_calls, child.bad);
                free(bus.bytes);
                return 1;
            }
            ++passed;
        }
    }
    free(bus.bytes);
    printf("world-map view-input dispatch checks: %u passed (all input/class byte pairs)\n",
           passed);
    return 0;
}
