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
static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t pending, uint8_t target_state) {
    bus->bytes[PENDING] = pending;
    bus->bytes[TARGET_STATE] = target_state;
    bus->bytes[CURRENT_REGION] = 0x55u;
    bus->bytes[MOVE_PHASE] = 0x77u;
    ChildState child = {memory, 0u, 0u};
    Lufia2CpuState cpu; InitCpu(&cpu);
    const Lufia2ExecutionResult result = Lufia2WorldMapApplyRegionRecord(
        memory, &cpu, Child, &child);
    const int guard = pending != 0u && target_state == 2u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869e70u && child.calls == (guard ? 0u : 1u) && !child.bad &&
        bus->bytes[CURRENT_REGION] == (guard ? 0x55u : 0u) &&
        bus->bytes[MOVE_PHASE] == 0x77u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x86u;
    if (!ok) fprintf(stderr, "pending=$%02X state=$%02X: flow=%u pc=$%06X calls=%u region=$%02X phase=$%02X\n",
        pending, target_state, (unsigned)result.flow, (unsigned)result.pc,
        child.calls, bus->bytes[CURRENT_REGION], bus->bytes[MOVE_PHASE]);
    return ok;
}
int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (unsigned pending = 0u; pending <= 0xffu; ++pending) {
        for (unsigned state = 0u; state <= 0xffu; ++state) {
            if (!RunCase(&bus, &memory, (uint8_t)pending, (uint8_t)state)) {
                free(bus.bytes);
                fprintf(stderr, "world-map region gate checks: %u/65536 passed\n", passed);
                return 1;
            }
            ++passed;
        }
    }
    free(bus.bytes);
    if (passed != 65536u) {
        fprintf(stderr, "world-map region gate checks: %u/65536 passed\n", passed);
        return 1;
    }
    printf("world-map region gate checks: %u passed\n", passed);
    return 0;
}
