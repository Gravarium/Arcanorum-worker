#include "core/cpu_internal.h"
#include "lufia2/menu.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SPELL_LIST = 0x7e2000u, RECORD_ID = 0x7e0a0bu,
       RECORD_BUFFER = 0x7e0b77u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState { const Lufia2Memory *memory; unsigned record_loads;
                            unsigned miscellaneous; } ChildState;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (bank >= 0x80u && bank <= 0xbfu && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[CanonicalAddress(address)];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[CanonicalAddress(address)] = value;
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (target == 0x81f404u) {
        const uint8_t id = state->memory->read_byte(state->memory->context, RECORD_ID);
        const uint8_t flags = (id & 1u) ? 0u : 0x40u;
        state->memory->write_byte(state->memory->context, RECORD_BUFFER + 8u, flags);
        LoadA8(cpu, flags);
        ++state->record_loads;
    } else if (target == 0x82895bu || target == 0x868b55u ||
               target == 0x8289bcu || target == 0x82ac84u) {
        ++state->miscellaneous;
    } else {
        return 0u;
    }
    if (frame_size == 2u)
        SimulateRtsFrame(state->memory, cpu);
    else if (frame_size == 3u)
        SimulateRtlFrame(state->memory, cpu);
    else
        return 0u;
    return 1u;
}
static int fail(const char *label, unsigned got, unsigned expected) {
    fprintf(stderr, "%s got=$%04X expected=$%04X\n", label, got, expected);
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {&memory, 0u, 0u};
    const uint8_t input[] = {1u, 2u, 3u, 0xffu, 4u};
    const uint8_t expected[36] = {2u, 4u, 1u, 3u};
    unsigned checks = 0u;

    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, 0x00002au, 0x00u);
    Write(&bus, 0x00002bu, 0x20u);
    for (unsigned i = 0u; i < 36u; ++i)
        Write(&bus, SPELL_LIST + i, i < sizeof(input) ? input[i] : 0xffu);

    const Lufia2ExecutionResult result =
        Lufia2MenuSortSpells(&memory, &cpu, Child, &child);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x82b42cu)
        return fail("sort return PC", result.pc, 0x82b42cu);
    ++checks;
    for (unsigned i = 0u; i < 36u; ++i) {
        const uint8_t wanted = i < 4u ? expected[i] : 0xffu;
        const uint8_t got = Read(&bus, SPELL_LIST + i);
        if (got != wanted)
            return fail("stable partition slot", ((unsigned)i << 8) | got,
                        ((unsigned)i << 8) | wanted);
        ++checks;
    }
    if (child.record_loads != 4u)
        return fail("spell record loads", child.record_loads, 4u);
    ++checks;
    if (child.miscellaneous != 4u)
        return fail("display/wait children", child.miscellaneous, 4u);
    ++checks;
    if (cpu.stack != 0x1ff0u || cpu.program_bank != 0x82u ||
        cpu.data_bank != 0x7eu || cpu.direct_page != 0u)
        return fail("CPU context", cpu.stack, 0x1ff0u);
    ++checks;

    printf("spell menu stable partition checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
