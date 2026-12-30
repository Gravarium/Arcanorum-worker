#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, PENDING = 0x8609e1u, TARGET_STATE = 0x8609e0u,
       CURRENT_REGION = 0x0009edu, MOVE_PHASE = 0x8611e3u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState { const Lufia2Memory *memory; unsigned calls; uint8_t bad; } ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    if (frame_size != 2u || child->calls != 0u || target != 0x869eddu ||
        site != 0x869e65u) child->bad = 1u;
    ++child->calls;
    cpu->carry = 1u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->decimal = 0u;
    SimulateRtsFrame(child->memory, cpu);
    return 1u;
}
static void InitCpu(Lufia2CpuState *cpu) {
    memset(cpu, 0, sizeof(*cpu));
    cpu->program_bank = 0x86u;
    cpu->data_bank = 0x86u;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
}
static int RunGuardCase(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->bytes[PENDING] = 1u;
    bus->bytes[TARGET_STATE] = 2u;
    bus->bytes[CURRENT_REGION] = 0x55u;
    bus->bytes[MOVE_PHASE] = 0x77u;
    ChildState child = {memory, 0u, 0u};
    Lufia2CpuState cpu; InitCpu(&cpu);
    const Lufia2ExecutionResult result = Lufia2WorldMapApplyRegionRecord(
        memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869e70u && child.calls == 0u && !child.bad &&
        bus->bytes[CURRENT_REGION] == 0x55u && bus->bytes[MOVE_PHASE] == 0x77u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x86u;
    if (!ok) fprintf(stderr, "pending/state-2 guard: flow=%u pc=$%06X calls=%u region=$%02X phase=$%02X\n",
        (unsigned)result.flow, (unsigned)result.pc, child.calls,
        bus->bytes[CURRENT_REGION], bus->bytes[MOVE_PHASE]);
    return ok;
}
static int RunNoRegionCase(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->bytes[CURRENT_REGION] = 0x55u;
    bus->bytes[MOVE_PHASE] = 0x77u;
    ChildState child = {memory, 0u, 0u};
    Lufia2CpuState cpu; InitCpu(&cpu);
    const Lufia2ExecutionResult result = Lufia2WorldMapApplyRegionRecord(
        memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869e70u && child.calls == 1u && !child.bad &&
        bus->bytes[CURRENT_REGION] == 0u && bus->bytes[MOVE_PHASE] == 0x77u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x86u;
    if (!ok) fprintf(stderr, "no-region branch: flow=%u pc=$%06X calls=%u region=$%02X phase=$%02X\n",
        (unsigned)result.flow, (unsigned)result.pc, child.calls,
        bus->bytes[CURRENT_REGION], bus->bytes[MOVE_PHASE]);
    return ok;
}
int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const unsigned passed = (unsigned)RunGuardCase(&bus, &memory) +
        (unsigned)RunNoRegionCase(&bus, &memory);
    free(bus.bytes);
    if (passed != 2u) {
        fprintf(stderr, "world-map region gate checks: %u/2 passed\n", passed);
        return 1;
    }
    printf("world-map region gate checks: %u passed\n", passed);
    return 0;
}
