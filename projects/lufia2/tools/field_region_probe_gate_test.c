#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, FIELD_FLAGS_MIRROR = 0x8305b5,
       ACTOR_STATE_MIRROR = 0x830622, ACTOR_X_MIRROR = 0x8306ba,
       ACTOR_Y_MIRROR = 0x8306e2, CONTROL_FLAGS = 0x7fd0a1,
       DP_PROBE_X_ADDR = 0x008f, DP_PROBE_Y_ADDR = 0x0091 };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static int ProbeCase(uint8_t field_flags, uint8_t actor_state, uint8_t control,
                     uint32_t expected_pc, uint8_t expected_db,
                     uint16_t expected_stack, uint8_t copied) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u; cpu.data_bank = 0x83u; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    bus.bytes[FIELD_FLAGS_MIRROR] = field_flags;
    bus.bytes[ACTOR_STATE_MIRROR] = actor_state;
    bus.bytes[ACTOR_X_MIRROR] = 9u; bus.bytes[ACTOR_Y_MIRROR] = 12u;
    bus.bytes[CONTROL_FLAGS] = control;
    const Lufia2ExecutionResult result = Lufia2FieldPrepareRegionProbe(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == expected_pc &&
        cpu.data_bank == expected_db && cpu.stack == expected_stack &&
        bus.bytes[DP_PROBE_X_ADDR] == (copied ? 9u : 0u) &&
        bus.bytes[DP_PROBE_Y_ADDR] == (copied ? 12u : 0u) &&
        bus.bytes[FIELD_FLAGS_MIRROR] == (copied ? (uint8_t)(field_flags & (uint8_t)~0x10u) : field_flags);
    if (!ok) fprintf(stderr, "probe field=%02x actor=%02x control=%02x got pc=%06x DB=%02x S=%04x dp=%u,%u flags=%02x expected=%06x DB=%02x S=%04x copy=%u\n",
        field_flags, actor_state, control, result.pc, cpu.data_bank, cpu.stack,
        bus.bytes[DP_PROBE_X_ADDR], bus.bytes[DP_PROBE_Y_ADDR], bus.bytes[FIELD_FLAGS_MIRROR],
        expected_pc, expected_db, expected_stack, copied);
    free(bus.bytes);
    return ok;
}
static int ScriptCase(uint8_t actor_state, uint8_t control, uint32_t expected_pc) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    bus.bytes[0x7e0000u + WRAM_ACTOR_STATE] = actor_state;
    bus.bytes[CONTROL_FLAGS] = control;
    const Lufia2ExecutionResult result = Lufia2FieldSelectRegionScript(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == expected_pc &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    if (!ok) fprintf(stderr, "script actor=%02x control=%02x got pc=%06x expected=%06x DB=%02x\n",
        actor_state, control, result.pc, expected_pc, cpu.data_bank);
    free(bus.bytes);
    return ok;
}
static int SceneCase(uint8_t scene, uint32_t expected_pc) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u; cpu.data_bank = 0x83u; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u; LoadA8(&cpu, scene);
    const Lufia2ExecutionResult result = Lufia2FieldSelectRegionScene(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == expected_pc &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x83u;
    if (!ok) fprintf(stderr, "scene=%02x got pc=%06x expected=%06x\n", scene, result.pc, expected_pc);
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned passed = 0u;
    passed += (unsigned)ProbeCase(0u, 0u, 0u, 0x83829eu, 0x83u, 0x1ff0u, 0u);
    passed += (unsigned)ProbeCase(0x10u, 0x80u, 0u, 0x83829eu, 0x83u, 0x1ff0u, 0u);
    passed += (unsigned)ProbeCase(0x10u, 0u, 0x08u, 0x83829eu, 0x83u, 0x1ff0u, 0u);
    passed += (unsigned)ProbeCase(0x10u, 0u, 0u, 0x838265u, 0x7eu, 0x1fefu, 1u);
    passed += (unsigned)ScriptCase(0u, 0u, 0x83827au);
    passed += (unsigned)ScriptCase(0u, 0x04u, 0x83827du);
    passed += (unsigned)ScriptCase(0x01u, 0u, 0x83827du);
    passed += (unsigned)SceneCase(0x0bu, 0x838289u);
    passed += (unsigned)SceneCase(0x0cu, 0x838292u);
    passed += (unsigned)SceneCase(0x0du, 0x83829bu);
    passed += (unsigned)SceneCase(0x0eu, 0x83829eu);
    if (passed != 11u) {
        fprintf(stderr, "FAIL region probe/scene selector cases: %u/11 passed\n", passed);
        return 1;
    }
    puts("region probe selector checks: 11 passed (probe gates, script gate, scene dispatch)");
    return 0;
}
