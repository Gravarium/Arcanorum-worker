#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, ACTOR_STATE_MIRROR = 0x830622,
       FIELD_FLAGS_MIRROR = 0x8305b5, TRIGGER_STATE_MIRROR = 0x8309a8,
       PENDING_EVENT = 0x7fd0a3, CONTROL_FLAGS = 0x7fd0a1 };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static int Case(uint8_t actor_state, uint8_t control, uint8_t field_flags,
                uint8_t trigger_state, uint8_t pending, uint32_t expected_pc,
                uint8_t expected_actor_state) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u; cpu.data_bank = 0x83u; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    bus.bytes[ACTOR_STATE_MIRROR] = actor_state;
    bus.bytes[FIELD_FLAGS_MIRROR] = field_flags;
    bus.bytes[TRIGGER_STATE_MIRROR] = trigger_state;
    bus.bytes[CONTROL_FLAGS] = control;
    bus.bytes[PENDING_EVENT] = pending;
    const Lufia2ExecutionResult result = Lufia2FieldPreparePendingEvent(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == expected_pc &&
        bus.bytes[ACTOR_STATE_MIRROR] == expected_actor_state &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x83u && cpu.data_bank == 0x83u;
    if (!ok) fprintf(stderr, "case state=%02x control=%02x field=%02x trigger=%02x pending=%02x got flow=%u pc=%06x state=%02x DB=%02x S=%04x expected pc=%06x state=%02x\n",
        actor_state, control, field_flags, trigger_state, pending, result.flow, result.pc,
        bus.bytes[ACTOR_STATE_MIRROR], cpu.data_bank, cpu.stack, expected_pc, expected_actor_state);
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned passed = 0u;
    passed += (unsigned)Case(0x00u, 0x04u, 0u, 0u, 1u, 0x83823bu, 0x00u);
    passed += (unsigned)Case(0xc0u, 0x04u, 0u, 0u, 1u, 0x83823bu, 0xc0u);
    passed += (unsigned)Case(0x40u, 0x08u, 0u, 0u, 1u, 0x83823bu, 0x40u);
    passed += (unsigned)Case(0x40u, 0x04u, 0x02u, 0u, 1u, 0x83823bu, 0x40u);
    passed += (unsigned)Case(0x40u, 0x00u, 0u, 0x08u, 1u, 0x83823bu, 0x40u);
    passed += (unsigned)Case(0x40u, 0x00u, 0u, 0u, 0u, 0x83823bu, 0x40u);
    passed += (unsigned)Case(0x40u, 0x04u, 0u, 0u, 1u, 0x83822au, 0x00u);
    for (unsigned value = 0u; value < 256u; ++value) {
        const uint8_t actor_state = (uint8_t)value;
        const int actor_gate = (actor_state & 0x40u) != 0u &&
                               (actor_state & 0x80u) == 0u;
        passed += (unsigned)Case(actor_state, 0x04u, 0u, 0u, 1u,
            actor_gate ? 0x83822au : 0x83823bu,
            actor_gate ? (uint8_t)(actor_state & (uint8_t)~0x40u) : actor_state);
    }
    for (unsigned value = 0u; value < 256u; ++value) {
        const uint8_t control = (uint8_t)value;
        const int accepted = (control & 0x04u) != 0u ||
                             (control & 0x38u) == 0u;
        passed += (unsigned)Case(0x40u, control, 0u, 0u, 1u,
            accepted ? 0x83822au : 0x83823bu, accepted ? 0u : 0x40u);
    }
    for (unsigned value = 0u; value < 256u; ++value) {
        const uint8_t flags = (uint8_t)value;
        const int accepted = (flags & 0x02u) == 0u;
        passed += (unsigned)Case(0x40u, 0x04u, flags, 0u, 1u,
            accepted ? 0x83822au : 0x83823bu, accepted ? 0u : 0x40u);
    }
    for (unsigned value = 0u; value < 256u; ++value) {
        const uint8_t trigger = (uint8_t)value;
        const int accepted = (trigger & 0x08u) == 0u;
        passed += (unsigned)Case(0x40u, 0u, 0u, trigger, 1u,
            accepted ? 0x83822au : 0x83823bu, accepted ? 0u : 0x40u);
    }
    for (unsigned value = 0u; value < 256u; ++value) {
        const uint8_t pending = (uint8_t)value;
        const int accepted = pending != 0u;
        passed += (unsigned)Case(0x40u, 0x04u, 0u, 0u, pending,
            accepted ? 0x83822au : 0x83823bu, accepted ? 0u : 0x40u);
    }
    if (passed != 1287u) {
        fprintf(stderr, "FAIL pending-event gate cases: %u/1287 passed\n", passed);
        return 1;
    }
    puts("pending-event gate checks: 1287 passed (five full byte-domain sweeps plus original cases)");
    return 0;
}
