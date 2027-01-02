#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, COLUMN_UPLOADS = 0x7fd4f8u,
       FADE_CONTROL = 0x0581u, BATTLE_RESULT = 0x7ff8a2u,
       BATTLE_SOURCE = 0x7ff8a3u, MAP_ID = 0x05acu };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    const uint32_t *targets;
    const uint32_t *sites;
    unsigned expected_calls;
    unsigned calls;
    uint16_t event_x;
    uint16_t event_y;
    uint8_t event_start_returned;
} ChildState;
static uint8_t Read(void *ctx, uint32_t address) {
    Bus *bus = ctx;
    address &= 0x00ffffffu;
    if (address == FADE_CONTROL && bus->bytes[address] != 0u) {
        bus->bytes[address] = 0u; /* synthetic NMI completes the fade request */
        return 0u;
    }
    return bus->bytes[address];
}
static void Write(void *ctx, uint32_t address, uint8_t value) {
    ((Bus *)ctx)->bytes[address & 0x00ffffffu] = value;
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    if (child->calls >= child->expected_calls ||
        target != child->targets[child->calls] || site != child->sites[child->calls])
        return 0u;
    if (target == 0x83b8bfu && frame_size != 2u)
        return 0u;
    if (target != 0x83b8bfu && frame_size != 3u)
        return 0u;
    if (target == 0x80e722u) {
        child->event_x = cpu->x;
        child->event_y = cpu->y;
        cpu->program_bank = 0x80u;
        const Lufia2ExecutionResult start = Lufia2FieldStartEvent(child->memory, cpu);
        child->event_start_returned =
            start.flow == LUFIA2_EXECUTION_RETURNED && start.pc == 0x80e72au;
        cpu->program_bank = 0x83u;
    }
    ++child->calls;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->decimal = 0u;
    if (frame_size == 2u) SimulateRtsFrame(child->memory, cpu);
    else SimulateRtlFrame(child->memory, cpu);
    return 1u;
}
static int Check(int ok, const char *label) {
    if (ok) return 0;
    fprintf(stderr, "FAIL %s\n", label);
    return 1;
}
static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t outcome, uint8_t source, uint8_t map,
                   const uint32_t *targets, const uint32_t *sites,
                   unsigned calls, uint8_t expected_flow, uint32_t expected_pc) {
    memset(bus->bytes, 0, BUS_SIZE);
    Write(bus, BATTLE_RESULT, outcome);
    Write(bus, BATTLE_SOURCE, source);
    Write(bus, MAP_ID, map);
    Write(bus, 0x7fd196u, 0xffu); /* no field event block installed */
    ChildState child = {memory, targets, sites, calls, 0u, 0u, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2FieldBattleTransition(
        memory, &cpu, Child, &child);
    int failures = 0;
    failures |= Check(result.flow == expected_flow && result.pc == expected_pc,
                      "transition return path");
    failures |= Check(child.calls == calls, "ordered child-call count");
    failures |= Check(cpu.accumulator_is_8_bit && !cpu.index_is_8_bit && !cpu.decimal,
                      "CPU width/mode state");
    if (outcome != 1u) {
        failures |= Check(child.event_x == 0u && child.event_y == 0x0cu,
                          "post-battle event selector 6");
        failures |= Check(child.event_start_returned,
                          "missing event-block sentinel return");
        failures |= Check(Read(bus, 0x7fd18cu) == 0u && Read(bus, 0x7fd193u) == 0u,
                          "no slot allocated without event block");
        failures |= Check(Read(bus, 0x7fd0f2u) == 0xf8u &&
                          Read(bus, 0x7fd0f3u) == 0u &&
                          Read(bus, 0x09aau) == 1u,
                          "regular fade request state");
    }
    if (expected_flow == LUFIA2_EXECUTION_BOUNDARY)
        failures |= Check(cpu.stack == 0x1fffu, "game-over handoff stack");
    if (failures) fprintf(stderr, "case outcome=%u source=%02x map=%02x calls=%u/%u pc=%06x flow=%u event=%04x/%04x\n", outcome, source, map, child.calls, calls, result.pc, result.flow, child.event_x, child.event_y);
    return failures;
}
int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint32_t base_targets[] = {0x8093feu, 0x838e66u, 0x83845bu, 0x80e722u};
    const uint32_t base_sites[] = {0x8383f5u, 0x8383f9u, 0x8383fdu, 0x838456u};
    const uint32_t contact_targets[] = {0x8093feu, 0x838e66u, 0x83845bu, 0x83b8bfu, 0x80e722u};
    const uint32_t contact_sites[] = {0x8383f5u, 0x8383f9u, 0x8383fdu, 0x83844du, 0x838456u};
    const uint32_t cave_loss_targets[] = {0x8093feu, 0x838e66u, 0x83845bu, 0x848b9cu};
    const uint32_t cave_loss_sites[] = {0x8383f5u, 0x8383f9u, 0x8383fdu, 0x838414u};
    int failures = 0;
    failures |= RunCase(&bus,&memory,0u,0u,2u,contact_targets,contact_sites,5u,
                        LUFIA2_EXECUTION_RETURNED,0x83845au);
    failures |= RunCase(&bus,&memory,0u,1u,2u,contact_targets,contact_sites,5u,
                        LUFIA2_EXECUTION_RETURNED,0x83845au);
    failures |= RunCase(&bus,&memory,0u,0xffu,2u,base_targets,base_sites,4u,
                        LUFIA2_EXECUTION_RETURNED,0x83845au);
    failures |= RunCase(&bus,&memory,1u,0u,0xf0u,cave_loss_targets,cave_loss_sites,4u,
                        LUFIA2_EXECUTION_RETURNED,0x83845au);
    failures |= RunCase(&bus,&memory,1u,0u,2u,base_targets,base_sites,3u,
                        LUFIA2_EXECUTION_BOUNDARY,0x83acefu);
    if (!failures) puts("field battle return checks: 28 passed");
    free(bus.bytes);
    return failures ? 1 : 0;
}
