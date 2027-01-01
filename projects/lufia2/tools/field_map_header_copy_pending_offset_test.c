#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "lufia2/system.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, HEADER_BANK = 0x90u, HEADER_POINTER = 0x8000u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint32_t targets[4];
    uint32_t sites[4];
    uint8_t frames[4];
    unsigned calls;
    uint8_t failed;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if ((address >> 16) == 0x83u && (address & 0xffffu) < 0x2000u)
        address = 0x7e0000u | (address & 0xffffu);
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if ((address >> 16) == 0x83u && (address & 0xffffu) < 0x2000u)
        address = 0x7e0000u | (address & 0xffffu);
    bus->bytes[address] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    static const uint32_t targets[] = {
        0x83057du, 0x80e844u, 0x80e722u, 0x80cbaeu
    };
    static const uint32_t sites[] = {
        0x83b618u, 0x83b659u, 0x83b663u, 0x83b667u
    };
    static const uint8_t frames[] = {2u, 3u, 3u, 3u};
    if (state->calls >= 4u || target != targets[state->calls] ||
        site != sites[state->calls] || frame_size != frames[state->calls]) {
        state->failed = 1u;
        return 0u;
    }
    state->targets[state->calls] = target;
    state->sites[state->calls] = site;
    state->frames[state->calls] = frame_size;
    const uint8_t return_bank = cpu->program_bank;

    if (state->calls == 0u) {
        const Lufia2ExecutionResult copy = Lufia2RamBlockMove(state->memory, cpu);
        if (copy.flow != LUFIA2_EXECUTION_RETURNED || copy.pc != 0x830580u) {
            state->failed = 1u;
            return 0u;
        }
        cpu->program_bank = return_bank;
        SimulateRtsFrame(state->memory, cpu);
    } else if (state->calls == 1u) {
        cpu->program_bank = 0x80u;
        const Lufia2ExecutionResult events =
            Lufia2FieldInitializeMapEvents(state->memory, cpu);
        if (events.flow != LUFIA2_EXECUTION_RETURNED || events.pc != 0x80e897u) {
            state->failed = 1u;
            return 0u;
        }
        cpu->program_bank = return_bank;
        SimulateRtlFrame(state->memory, cpu);
    } else {
        cpu->program_bank = return_bank;
        SimulateRtlFrame(state->memory, cpu);
    }
    ++state->calls;
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, 0x7e0000u | WRAM_FIELD_MAP_ID, 1u);
    Write(&bus, 0x00cffcbfu, (uint8_t)HEADER_POINTER);
    Write(&bus, 0x00cffcc0u, (uint8_t)(HEADER_POINTER >> 8));
    Write(&bus, 0x00cffcc1u, HEADER_BANK);
    Write(&bus, 0x7e057du, 0x54u);
    Write(&bus, 0x7e0580u, 0x60u);

    /* Header length is 0x40 bytes; F016 points at the record terminator. */
    for (uint16_t offset = 0u; offset < 0x40u; ++offset)
        Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | offset, 0u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER, 0x3fu);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x16u, 0x30u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x28u, 0x50u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x29u, 0x00u);
    Write(&bus, ((uint32_t)HEADER_BANK << 16) | HEADER_POINTER | 0x30u, 0xffu);
    ChildState child = {.memory = &memory};
    const Lufia2ExecutionResult result =
        Lufia2FieldLoadMapHeader(&memory, &cpu, Child, &child);

    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x83b66du &&
        !child.failed && child.calls == 4u && child.targets[0] == 0x83057du &&
        child.targets[1] == 0x80e844u && child.targets[2] == 0x80e722u &&
        child.targets[3] == 0x80cbaeu && child.sites[0] == 0x83b618u &&
        child.sites[1] == 0x83b659u && child.sites[2] == 0x83b663u &&
        child.sites[3] == 0x83b667u && child.frames[0] == 2u &&
        child.frames[1] == 3u && child.frames[2] == 3u && child.frames[3] == 3u &&
        Read(&bus, 0x7ef028u) == 0x50u && Read(&bus, 0x7ef029u) == 0x00u &&
        Read(&bus, 0x7ef030u) == 0xffu && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x83u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr,
            "header copy pending offset: flow=%u pc=$%06X calls=%u pending=$%02X%02X terminator=$%02X stack=$%04X PB=$%02X DB=$%02X\n",
            result.flow, result.pc, child.calls, Read(&bus, 0x7ef029u),
            Read(&bus, 0x7ef028u), Read(&bus, 0x7ef030u), cpu.stack,
            cpu.program_bank, cpu.data_bank);
        free(bus.bytes);
        return 1;
    }
    printf("map header pending-offset copy: 1 integrated case passed (actual block move, F028 source bytes, record sentinel, event children)\n");
    free(bus.bytes);
    return 0;
}
