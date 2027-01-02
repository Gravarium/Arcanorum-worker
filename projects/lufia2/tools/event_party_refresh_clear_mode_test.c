#include "core/child_call.h"
#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24 };

typedef struct TestBus { uint8_t *bytes; } TestBus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint32_t targets[3];
    uint8_t mode_at_actor_update;
    uint8_t state_at_actor_update;
    uint8_t mode_at_sprite_refresh;
    uint8_t state_at_sprite_refresh;
    unsigned calls;
    uint8_t bad;
} Trace;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16u);
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        (uint16_t)address < 0x2000u)
        return 0x7e0000u | (uint16_t)address;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    const TestBus *bus = context;
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[Canonical(address)] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    if (trace->calls >= 3u || frame_size != 3u ||
        (target != 0x83bb93u && target != 0x83a21au && target != 0x83ab4fu)) {
        trace->bad = 1u;
        return 0u;
    }
    trace->targets[trace->calls++] = target;
    if (target == 0x83bb93u) {
        trace->mode_at_actor_update = Read((void *)trace->memory->context, 0x72u);
        trace->state_at_actor_update =
            Read((void *)trace->memory->context, 0x7e0000u | WRAM_ACTOR_STATE);
    } else if (target == 0x83a21au) {
        trace->mode_at_sprite_refresh = Read((void *)trace->memory->context, 0x72u);
        trace->state_at_sprite_refresh =
            Read((void *)trace->memory->context, 0x7e0000u | WRAM_ACTOR_STATE);
    }
    (void)site;
    cpu->program_bank = 0x80u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 1u;
    cpu->decimal = 0u;
    SimulateRtlFrame(trace->memory, cpu);
    return 1u;
}

static int RunCase(TestBus *bus, const Lufia2Memory *memory, uint8_t clear_mode) {
    memset(bus->bytes, 0, BUS_SIZE);
    Trace trace = {memory, {0u, 0u, 0u}, 0u, 0u, 0u, 0u, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    bus->bytes[0x7e0072u] = 0xa7u;
    bus->bytes[0x7e0000u | WRAM_ACTOR_STATE] = 0x54u;
    bus->bytes[0x7e0000u | DP_ACTOR_SLOT] = 0x03u;

    const Lufia2ExecutionResult result = clear_mode
        ? Lufia2FieldRefreshEventPartyClearMode(memory, &cpu, Child, &trace)
        : Lufia2FieldRefreshEventParty(memory, &cpu, Child, &trace);
    const uint8_t expected_mode = clear_mode ? 0xa6u : 0xa7u;
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x80cc35u && cpu.resume_pc == 0x80cc35u &&
        trace.calls == 3u && !trace.bad &&
        trace.targets[0] == 0x83bb93u && trace.targets[1] == 0x83a21au &&
        trace.targets[2] == 0x83ab4fu &&
        trace.mode_at_actor_update == expected_mode &&
        trace.mode_at_sprite_refresh == expected_mode &&
        trace.state_at_actor_update == 0x55u &&
        trace.state_at_sprite_refresh == 0x55u &&
        bus->bytes[0x7e0072u] == expected_mode &&
        bus->bytes[0x7e0000u | WRAM_ACTOR_STATE] == 0x54u &&
        bus->bytes[0x7e0000u | DP_ACTOR_SLOT] == 0x03u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u &&
        cpu.index_is_8_bit == 0u;
    if (!ok) fprintf(stderr,
        "clear-mode=%u flow=%u pc=%06X calls=%u mode=%02X/%02X state=%02X/%02X final=%02X stack=%04X bad=%u\n",
        clear_mode, (unsigned)result.flow, result.pc, trace.calls,
        trace.mode_at_actor_update, trace.mode_at_sprite_refresh,
        trace.state_at_actor_update, trace.state_at_sprite_refresh,
        bus->bytes[0x7e0072u], cpu.stack, trace.bad);
    return ok;
}

int main(void) {
    TestBus bus = {(uint8_t *)calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int ordinary = RunCase(&bus, &memory, 0u);
    const int clear = RunCase(&bus, &memory, 1u);
    free(bus.bytes);
    if (!ordinary || !clear) return 1;
    puts("event party refresh clear-mode checks: 2 paths passed");
    return 0;
}
