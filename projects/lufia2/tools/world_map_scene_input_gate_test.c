#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, POSITION_X = 0x8611e8u, POSITION_Y = 0x8611eau };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t bad;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    if (child->calls != 0u || target != 0x86973cu || site != 0x869738u ||
        frame_size != 2u)
        child->bad = 1u;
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
    unsigned passed = 0u;
    for (unsigned x = 0u; x <= 0xffu; ++x) {
        for (unsigned y = 0u; y <= 0xffu; ++y) {
            bus.bytes[POSITION_X] = (uint8_t)x;
            bus.bytes[POSITION_Y] = (uint8_t)y;
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x86u;
            cpu.data_bank = 0x86u;
            cpu.stack = 0x1ff0u;
            cpu.accumulator_is_8_bit = 1u;
            cpu.index_is_8_bit = 0u;
            ChildState child = {&memory, 0u, 0u};
            const Lufia2ExecutionResult result = Lufia2WorldMapHandleSceneInput(
                &memory, &cpu, Child, &child);
            const uint8_t centered = ((x & 0x0fu) == 8u && (y & 0x0fu) == 8u);
            const uint32_t expected_pc = centered ? 0x86973bu : 0x8696ceu;
            if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != expected_pc ||
                child.calls != (centered ? 1u : 0u) || child.bad ||
                cpu.stack != 0x1ff0u || cpu.data_bank != 0x86u ||
                !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
                fprintf(stderr,
                    "position $%02X/$%02X: flow=%u pc=$%06X calls=%u expected=$%06X\n",
                    x, y, (unsigned)result.flow, (unsigned)result.pc,
                    child.calls, expected_pc);
                free(bus.bytes);
                return 1;
            }
            ++passed;
        }
    }
    free(bus.bytes);
    printf("world-map scene input alignment checks: %u passed\n", passed);
    return 0;
}
