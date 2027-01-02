#include "core/cpu_internal.h"
#include "lufia2/text.h"

#include <stdint.h>
#include <stdio.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_scene_setup.c"

typedef struct ChildState { unsigned calls; } ChildState;
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)cpu; (void)target; (void)site; (void)frame_size;
    ++state->calls;
    return 0u;
}
static void ValidCpu(Lufia2CpuState *cpu) {
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x80u;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
}
static void Corrupt(Lufia2CpuState *cpu, unsigned field) {
    switch (field) {
    case 0u: cpu->program_bank = 0x81u; break;
    case 1u: cpu->accumulator_is_8_bit = 0u; break;
    case 2u: cpu->index_is_8_bit = 1u; break;
    case 3u: cpu->direct_page = 1u; break;
    case 4u: cpu->decimal = 1u; break;
    case 5u: cpu->stack = 0x1f0fu; break;
    default: cpu->stack = 0x1ffdu; break;
    }
}
static Lufia2ExecutionResult RunHandler(unsigned handler, Lufia2CpuState *cpu,
                                         ChildState *state) {
    const Lufia2Memory memory = {0};
    switch (handler) {
    case 0u: return Lufia2TextFindFreeActorSlot(&memory, cpu);
    case 1u: return Lufia2TextPlaceActorFromScript(&memory, cpu, Child, state);
    case 2u: return Lufia2TextPlaceNextSceneActor(&memory, cpu, Child, state);
    default: return Lufia2TextSetWindowMode(&memory, cpu, Child, state);
    }
}
int main(void) {
    static const uint32_t handoff_pc[4] = {0x80c1c3u, 0x80bc98u, 0x80bc3du, 0x80bcbcu};
    unsigned checks = 0u;
    for (unsigned handler = 0u; handler < 4u; ++handler) {
        for (unsigned field = 0u; field < 7u; ++field) {
            Lufia2CpuState cpu;
            ValidCpu(&cpu);
            Corrupt(&cpu, field);
            ChildState state = {0u};
            const Lufia2ExecutionResult result = RunHandler(handler, &cpu, &state);
            if (result.flow != LUFIA2_EXECUTION_BOUNDARY ||
                result.pc != handoff_pc[handler] || state.calls != 0u) {
                fprintf(stderr, "handler=%u field=%u flow=%u pc=$%06X child_calls=%u\n",
                        handler, field, result.flow, result.pc, state.calls);
                return 1;
            }
            ++checks;
        }
    }
    for (unsigned handler = 1u; handler < 4u; ++handler) {
        Lufia2CpuState cpu;
        ValidCpu(&cpu);
        ChildState state = {0u};
        const Lufia2ExecutionResult result = handler == 1u ?
            Lufia2TextPlaceActorFromScript(NULL, &cpu, NULL, &state) :
            handler == 2u ? Lufia2TextPlaceNextSceneActor(NULL, &cpu, NULL, &state) :
            Lufia2TextSetWindowMode(NULL, &cpu, NULL, &state);
        if (result.flow != LUFIA2_EXECUTION_BOUNDARY ||
            result.pc != handoff_pc[handler] || state.calls != 0u) {
            fprintf(stderr, "null-child handler=%u flow=%u pc=$%06X calls=%u\n",
                    handler, result.flow, result.pc, state.calls);
            return 1;
        }
        ++checks;
    }
    printf("text scene setup guards: %u checks passed (four handlers × seven invalid contexts; three null-child gates)\n", checks);
    return 0;
}
