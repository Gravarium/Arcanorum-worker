#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, WORLD_MAP_MODE = 0x8611deu };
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
    if (child->calls != 0u || target != 0x869766u || site != 0x86975du ||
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
    for (unsigned mode = 0u; mode <= 0xffu; ++mode) {
        bus.bytes[WORLD_MAP_MODE] = (uint8_t)mode;
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x86u;
        cpu.data_bank = 0x86u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        ChildState child = {&memory, 0u, 0u};
        const Lufia2ExecutionResult result = Lufia2WorldMapMaybeReadPlayerInput(
            &memory, &cpu, Child, &child);
        const uint8_t expected_calls = (mode & 0x80u) == 0u;
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x869762u ||
            child.calls != expected_calls || child.bad ||
            cpu.stack != 0x1ff0u || cpu.data_bank != 0x86u ||
            !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
            fprintf(stderr,
                "map mode $%02X: flow=%u pc=$%06X calls=%u expected=%u\n",
                mode, (unsigned)result.flow, (unsigned)result.pc,
                child.calls, expected_calls);
            free(bus.bytes);
            return 1;
        }
        ++passed;
    }
    free(bus.bytes);
    printf("world-map maybe-input gate checks: %u passed (all map-mode bytes)\n",
           passed);
    return 0;
}
