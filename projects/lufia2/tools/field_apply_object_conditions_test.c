#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, TABLE = 0x91b8b5, FLAG_BITS = 0x91093b,
       LIST_POINTER = WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET,
       SELECTED_ID = WRAM_FIELD_SELECTED_OBJECT_RECORD_ID };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned selectors, resolvers, loads, applies;
    uint8_t selected[2];
} ChildState;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (target == 0x8ec338u || target == 0x8ec34fu) {
        const uint8_t return_bank = cpu->program_bank;
        cpu->program_bank = 0x8eu;
        const Lufia2ExecutionResult result = target == 0x8ec338u
            ? Lufia2FieldSelectObjectCondition(state->memory, cpu)
            : Lufia2FieldResolveObjectCondition(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) return 0u;
        cpu->program_bank = return_bank;
        if (target == 0x8ec338u) ++state->selectors;
        else ++state->resolvers;
    } else if (target == 0x8387a3u) {
        if (state->loads < 2u)
            state->selected[state->loads] = Read(state->memory->context, SELECTED_ID);
        ++state->loads;
    } else if (target == 0x83873fu) {
        ++state->applies;
    } else {
        return 0u;
    }
    if (frame_size == 3u) SimulateRtlFrame(state->memory, cpu);
    else SimulateRtsFrame(state->memory, cpu);
    return 1u;
}
int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {&memory, 0u, 0u, 0u, 0u, {0u, 0u}};
    cpu.program_bank = 0x83u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    /* This pointer is read from the explicit $7F:D1A0 WRAM address. */
    bus.bytes[LIST_POINTER] = 0x20u;
    bus.bytes[LIST_POINTER + 1u] = 0x00u;
    const uint8_t records[] = {0x05u, 0x08u, 0u, 0x86u, 0x10u, 0u,
                               0x07u, 0x18u, 0u, 0xffu};
    for (unsigned i = 0u; i < sizeof(records); ++i)
        bus.bytes[TABLE + 0x20u + i] = records[i];
    for (unsigned bit = 0u; bit < 8u; ++bit)
        bus.bytes[0x80be45u + bit] = (uint8_t)(1u << bit);
    bus.bytes[FLAG_BITS + 1u] = 0x01u;  /* normal flag 8 */
    bus.bytes[FLAG_BITS + 34u] = 0x01u; /* extended flag 16 */
    const Lufia2ExecutionResult result = Lufia2FieldApplyObjectConditions(
        &memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x838727u &&
        child.selectors == 3u && child.resolvers == 3u && child.loads == 2u &&
        child.applies == 2u && child.selected[0] == 5u && child.selected[1] == 6u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu && cpu.program_bank == 0x83u;
    if (!ok) {
        fprintf(stderr, "FAIL apply object conditions: flow=%u pc=%06x select=%u resolve=%u load=%u apply=%u IDs=%u,%u Y=%04x S=%04x DB=%02x PB=%02x\n",
            result.flow, result.pc, child.selectors, child.resolvers, child.loads,
            child.applies, child.selected[0], child.selected[1], cpu.y, cpu.stack,
            cpu.data_bank, cpu.program_bank);
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    puts("field apply object-condition checks: 1 passed (3 records, 2 matched object updates)");
    return 0;
}
