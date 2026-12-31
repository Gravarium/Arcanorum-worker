#include "lufia2/field_frame_ops.h"
#include "lufia2/field.h"
#include "core/cpu_internal.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, DP_SECOND_PAD_HIGH = DP_BUTTONS_HELD + 3u };

typedef struct Bus {
    uint8_t *bytes;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int Check(int condition, const char *label) {
    if (condition) return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

static void ClearFrameState(Bus *bus) {
    memset(bus->bytes + 0x7e0000u, 0, 0x2000u);
    memset(bus->bytes + 0x830000u, 0, 0x2000u);
    memset(bus->bytes, 0, 0x100u);
}

static Lufia2CpuState FieldCpu(void) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x83u;
    cpu.accumulator_is_8_bit = 1u;
    return cpu;
}

static int CheckHandoff(const Lufia2ExecutionResult result,
                        const Lufia2CpuState *cpu, uint32_t pc,
                        const char *label) {
    const int okay = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == pc && cpu->resume_pc == pc;
    if (!okay)
        fprintf(stderr, "%s: flow=%u result=$%06X resume=$%06X\n",
                label, (unsigned)result.flow, result.pc, cpu->resume_pc);
    return Check(okay, label);
}

typedef struct LoopProbe {
    const Lufia2Memory *memory;
    uint32_t targets[16];
    uint32_t sites[16];
    uint8_t frames[16];
    uint8_t calls;
    uint8_t malformed;
} LoopProbe;

static uint8_t SceneLoopChild(void *context, Lufia2CpuState *cpu,
                              uint32_t target, uint32_t site,
                              uint8_t frame_size) {
    LoopProbe *probe = context;
    if (probe->calls >= 4u) {
        probe->malformed = 1u;
        return 0u;
    }
    const unsigned index = probe->calls++;
    probe->targets[index] = target;
    probe->sites[index] = site;
    probe->frames[index] = frame_size;
    if (index == 3u) return 0u;
    if (frame_size == 2u)
        SimulateRtsFrame(probe->memory, cpu);
    else if (frame_size == 3u)
        SimulateRtlFrame(probe->memory, cpu);
    else {
        probe->malformed = 1u;
        return 0u;
    }
    return 1u;
}

static uint8_t UpdateLoopChild(void *context, Lufia2CpuState *cpu,
                               uint32_t target, uint32_t site,
                               uint8_t frame_size) {
    static const uint32_t targets[] = {
        0x83900cu, 0x83aeb5u, 0x809c72u, 0x8383a0u, 0x838682u,
        0x83bb93u, 0x83e03eu, 0x8ebd77u, 0x83a21au, 0x8381c6u,
        0x838103u, 0x83867bu, 0x83900cu
    };
    static const uint32_t sites[] = {
        0x838004u, 0x838070u, 0x838073u, 0x838077u, 0x83807au,
        0x83807du, 0x838081u, 0x838084u, 0x838088u, 0x83808cu,
        0x83808fu, 0x8380b0u, 0x838004u
    };
    static const uint8_t frames[] = {2u, 2u, 3u, 2u, 2u, 3u, 2u,
                                     3u, 3u, 2u, 2u, 2u, 2u};
    LoopProbe *probe = context;
    const unsigned index = probe->calls++;
    if (index >= sizeof(targets) / sizeof(targets[0])) {
        probe->malformed = 1u;
        return 0u;
    }
    probe->targets[index] = target;
    probe->sites[index] = site;
    probe->frames[index] = frame_size;
    if (target != targets[index] || site != sites[index] ||
        frame_size != frames[index]) {
        probe->malformed = 1u;
    }
    if (index == sizeof(targets) / sizeof(targets[0]) - 1u) return 0u;
    if (frame_size == 2u)
        SimulateRtsFrame(probe->memory, cpu);
    else
        SimulateRtlFrame(probe->memory, cpu);
    if (index == 11u) cpu->zero = 1u;
    return 1u;
}

typedef struct FrameLimitProbe {
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t malformed;
} FrameLimitProbe;

static uint8_t FrameLimitChild(void *context, Lufia2CpuState *cpu,
                               uint32_t target, uint32_t site,
                               uint8_t frame_size) {
    FrameLimitProbe *probe = context;
    ++probe->calls;
    if (target != 0x83900cu || site != 0x838004u || frame_size != 2u) {
        probe->malformed = 1u;
        return 0u;
    }
    SimulateRtsFrame(probe->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    int failures = 0;
    unsigned checks = 0;

    ClearFrameState(&bus);
    Write(&bus, 0x7e0000u + WRAM_UNK_7E057C, 1u);
    Write(&bus, DP_SECOND_PAD_HIGH, 0x10u);
    Write(&bus, 0x7e0000u + WRAM_FIELD_FLAGS, 0xa8u);
    Lufia2FieldFrameDecision decision =
        Lufia2FieldSelectFrameAction(&memory, 0x7eu, 0u);
    failures |= !Check(decision.action == LUFIA2_FIELD_FRAME_WAIT &&
        decision.tested_second_pad && decision.second_pad == 0x10u &&
        decision.value == 0x10u, "second-pad gate returns wait first");
    ++checks;
    failures |= !Check(Read(&bus, 0x7e0000u + WRAM_FIELD_FLAGS) == 0xa8u,
        "wait gate preserves pending field flags");
    ++checks;
    failures |= !Check(Read(&bus, 0x7e0000u + WRAM_SOUND_COMMAND) == 0xffu,
        "every selector call initializes sound command");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, 0x7e0000u + WRAM_FIELD_FLAGS, 0xa8u);
    Write(&bus, 0x7e0000u + WRAM_FIELD_RELOAD_FLAGS, 8u);
    decision = Lufia2FieldSelectFrameAction(&memory, 0x7eu, 0u);
    failures |= !Check(decision.action == LUFIA2_FIELD_FRAME_TRANSITION &&
        decision.value == 8u, "reload transition outranks map and scene flags");
    ++checks;
    failures |= !Check(Read(&bus, 0x7e0000u + WRAM_FIELD_FLAGS) == 0x28u,
        "transition consumes only request bit and retains lower flags");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, 0x7e0000u + WRAM_FIELD_FLAGS, 0xa8u);
    decision = Lufia2FieldSelectFrameAction(&memory, 0x7eu, 0u);
    failures |= !Check(decision.action == LUFIA2_FIELD_FRAME_CHANGE_MAP &&
        decision.value == 8u, "map request outranks scene request");
    ++checks;
    failures |= !Check(Read(&bus, 0x7e0000u + WRAM_FIELD_FLAGS) == 0x20u,
        "map action consumes both 0x80 and 0x08 flags");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, 0x7e0000u + WRAM_ACTOR_STATE, 0x80u);
    Write(&bus, 0x7e0000u + WRAM_FIELD_FLAGS, 0xa0u);
    decision = Lufia2FieldSelectFrameAction(&memory, 0x7eu, 0u);
    failures |= !Check(decision.action == LUFIA2_FIELD_FRAME_CHANGE_SCENE,
        "scene request remains available while actor is busy");
    ++checks;
    failures |= !Check(Read(&bus, 0x7e0000u + WRAM_FIELD_FLAGS) == 0x80u,
        "busy actor leaves map-transition request pending");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, 0x7e0000u + WRAM_FIELD_REQUESTS, 1u);
    Write(&bus, 0x7e0000u + WRAM_FIELD_FLAGS, 0x80u);
    decision = Lufia2FieldSelectFrameAction(&memory, 0x7eu, 0u);
    failures |= !Check(decision.action == LUFIA2_FIELD_FRAME_UPDATE &&
        Read(&bus, 0x7e0000u + WRAM_FIELD_FLAGS) == 0x80u,
        "pending field request defers and retains map-transition request");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, 0x7e0000u + WRAM_FIELD_FLAGS, 0x80u);
    decision = Lufia2FieldSelectFrameAction(&memory, 0x7eu, 0u);
    failures |= !Check(decision.action == LUFIA2_FIELD_FRAME_UPDATE &&
        Read(&bus, 0x7e0000u + WRAM_FIELD_FLAGS) == 0u,
        "eligible map-transition request is consumed without reload bits");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, 0x830000u + WRAM_FIELD_FLAGS, 0xa8u);
    Write(&bus, 0x830000u + WRAM_FIELD_RELOAD_FLAGS, 8u);
    Lufia2CpuState cpu = FieldCpu();
    Lufia2ExecutionResult result = Lufia2FieldPrepareFrame(&memory, &cpu);
    failures |= !CheckHandoff(result, &cpu, 0x838031u,
        "prepare-frame dispatches transition to its handoff PC");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, 0x830000u + WRAM_FIELD_FLAGS, 0xa8u);
    cpu = FieldCpu();
    result = Lufia2FieldPrepareFrame(&memory, &cpu);
    failures |= !CheckHandoff(result, &cpu, 0x83803du,
        "prepare-frame dispatches map change to its handoff PC");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, 0x830000u + WRAM_ACTOR_STATE, 0x80u);
    Write(&bus, 0x830000u + WRAM_FIELD_FLAGS, 0x20u);
    cpu = FieldCpu();
    result = Lufia2FieldPrepareFrame(&memory, &cpu);
    failures |= !CheckHandoff(result, &cpu, 0x838069u,
        "prepare-frame dispatches scene change to its handoff PC");
    ++checks;

    ClearFrameState(&bus);
    cpu = FieldCpu();
    result = Lufia2FieldPrepareFrame(&memory, &cpu);
    failures |= !CheckHandoff(result, &cpu, 0x838070u,
        "prepare-frame dispatches normal update to its handoff PC");
    ++checks;
    failures |= !Check(cpu.zero && (uint8_t)cpu.accumulator == 0x20u,
        "normal update returns its branch selector in A and sets Z");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, DP_SECOND_PAD_HIGH, 0xd0u);
    Write(&bus, 0x830000u + WRAM_UNK_7E057C, 1u);
    cpu = FieldCpu();
    result = Lufia2FieldPrepareFrame(&memory, &cpu);
    failures |= !CheckHandoff(result, &cpu, 0x838004u,
        "prepare-frame dispatches wait to its handoff PC");
    ++checks;
    failures |= !Check(cpu.overflow && cpu.negative &&
        (uint8_t)cpu.accumulator == 0x10u,
        "wait preserves second-pad V/N flags and selector A");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, 0x830000u + WRAM_ACTOR_STATE, 0x80u);
    Write(&bus, 0x830000u + WRAM_FIELD_FLAGS, 0x20u);
    cpu = FieldCpu();
    cpu.stack = 0x1ff0u;
    LoopProbe probe = {.memory = &memory};
    result = Lufia2FieldRunLoop(&memory, &cpu, SceneLoopChild, &probe);
    failures |= !Check(result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
        result.pc == 0x838070u && !probe.malformed && probe.calls == 4u,
        "scene return resumes the next frame and reaches normal services");
    ++checks;
    failures |= !Check(probe.targets[0] == 0x83900cu &&
        probe.targets[1] == 0x8eb28fu && probe.targets[2] == 0x83900cu &&
        probe.targets[3] == 0x83aeb5u && probe.sites[0] == 0x838004u &&
        probe.sites[1] == 0x838069u && probe.sites[2] == 0x838004u &&
        probe.sites[3] == 0x838070u,
        "scene child is followed by frame wait then update service");
    ++checks;
    failures |= !Check(probe.frames[0] == 2u && probe.frames[1] == 3u &&
        probe.frames[2] == 2u && probe.frames[3] == 2u &&
        cpu.stack == 0x1feeu,
        "RTS/RTL returns restore frames before the intentional unwind");
    ++checks;

    ClearFrameState(&bus);
    cpu = FieldCpu();
    cpu.stack = 0x1ff0u;
    LoopProbe update_probe = {.memory = &memory};
    result = Lufia2FieldRunLoop(&memory, &cpu, UpdateLoopChild, &update_probe);
    failures |= !Check(result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
        result.pc == 0x838004u && !update_probe.malformed &&
        update_probe.calls == 13u,
        "normal update returns through all services and reaches next frame wait");
    ++checks;
    failures |= !Check(update_probe.targets[1] == 0x83aeb5u &&
        update_probe.targets[10] == 0x838103u &&
        update_probe.targets[11] == 0x83867bu &&
        update_probe.targets[12] == 0x83900cu,
        "normal update service order reaches gate then next-frame wait");
    ++checks;
    failures |= !Check(cpu.stack == 0x1feeu,
        "normal update unwinds only at the final synthetic wait child");
    ++checks;

    ClearFrameState(&bus);
    Write(&bus, 0x830000u + WRAM_UNK_7E057C, 1u);
    Write(&bus, DP_SECOND_PAD_HIGH, 0x10u);
    cpu = FieldCpu();
    cpu.stack = 0x1ff0u;
    FrameLimitProbe limit_probe = {.memory = &memory};
    result = Lufia2FieldRunLoop(&memory, &cpu, FrameLimitChild, &limit_probe);
    failures |= !Check(result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x838004u && limit_probe.calls == 4096u &&
        !limit_probe.malformed,
        "wait-only loop reaches the 4096-frame port budget handoff");
    ++checks;
    failures |= !Check(cpu.stack == 0x1ff0u,
        "all 4096 wait-child RTS frames restore the caller stack");
    ++checks;

    ClearFrameState(&bus);
    cpu = FieldCpu();
    cpu.accumulator_is_8_bit = 0u;
    result = Lufia2FieldPrepareFrame(&memory, &cpu);
    failures |= !CheckHandoff(result, &cpu, 0x838007u,
        "wrong accumulator width hands off before the selector");
    ++checks;

    free(bus.bytes);
    if (failures) {
        fprintf(stderr, "field frame action checks: %u completed with failures\n",
                checks);
        return 1;
    }
    printf("field frame action checks: %u passed\n", checks);
    return 0;
}
