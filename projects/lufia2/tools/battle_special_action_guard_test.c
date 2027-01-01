#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ACTION_WORK = 0x7ff454u,
    ACTION_PARAMETER = ACTION_WORK + 8u,
    CAPSULE_MARKER = 0x10u
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

typedef struct ChildState {
    unsigned calls;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    const Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)cpu;
    (void)target;
    (void)site;
    (void)frame_size;
    ++state->calls;
    return 0u;
}

static void InitCpu(Lufia2CpuState *cpu) {
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x81u;
    cpu->data_bank = 0x97u;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;

    Lufia2CpuState cpu;
    ChildState child = {0u};
    InitCpu(&cpu);
    Write(&bus, ACTION_PARAMETER, 0u);
    Write(&bus, ACTION_PARAMETER + 1u, 0u);
    Lufia2ExecutionResult result =
        Lufia2BattleIpAction(&memory, &cpu, Child, &child);
    if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != 0x81ab6au ||
        cpu.resume_pc != 0x81ab6au || cpu.stack != 0x1ff0u || child.calls != 0u) {
        fprintf(stderr, "IP zero-parameter handoff mismatch: flow=%u pc=$%06X resume=$%06X calls=%u\n",
                result.flow, result.pc, cpu.resume_pc, child.calls);
        free(bus.bytes);
        return 1;
    }
    ++checks;

    const uint8_t invalid_capsule_actors[] = {0x0fu, 0x80u};
    for (unsigned index = 0u; index < sizeof(invalid_capsule_actors); ++index) {
        InitCpu(&cpu);
        child.calls = 0u;
        Write(&bus, ACTION_WORK, invalid_capsule_actors[index]);
        result = Lufia2BattleCapsuleAction(&memory, &cpu, Child, &child);
        if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != 0x81ad8cu ||
            cpu.resume_pc != 0x81ad8cu || cpu.stack != 0x1ff0u || child.calls != 0u) {
            fprintf(stderr, "Capsule actor $%02X handoff mismatch: flow=%u pc=$%06X calls=%u\n",
                    invalid_capsule_actors[index], result.flow, result.pc, child.calls);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }

    free(bus.bytes);
    printf("battle special-action guard test: %u checks passed\n", checks);
    return 0;
}
