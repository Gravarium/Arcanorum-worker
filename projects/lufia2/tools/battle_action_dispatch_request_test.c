#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, ACTION_TABLE = 0x81a867u,
       DISPATCH_ACTOR = 0x7ff44eu, DISPATCH_TARGET_MASK = 0x7ff450u,
       DISPATCH_TYPE = 0x7ff454u, TARGET_REQUEST = 0x7e0a5du };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Calls {
    const Lufia2Memory *memory;
    Bus *bus;
    unsigned count;
    uint8_t action_type;
    uint8_t actor_marker;
    uint16_t target_mask;
} Calls;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[Canonical(address)] = (uint8_t)value;
    bus->bytes[Canonical(address + 1u)] = (uint8_t)(value >> 8);
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[Canonical(address)] |
        ((uint16_t)bus->bytes[Canonical(address + 1u)] << 8));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Calls *calls = context;
    ++calls->count;
    if (calls->count == 1u && target == 0x85cd8cu && site == 0x81a832u && frame_size == 3u) {
        Write(calls->bus, DISPATCH_ACTOR, calls->actor_marker);
        Write16(calls->bus, DISPATCH_TARGET_MASK, calls->target_mask);
        Write(calls->bus, DISPATCH_TYPE, calls->action_type);
        SimulateRtlFrame(calls->memory, cpu);
        return 1u;
    }
    if (calls->count == 2u && target == 0x81b228u && site == 0x81a841u && frame_size == 2u) {
        SimulateRtsFrame(calls->memory, cpu);
        return 1u;
    }
    if (calls->count == 3u && target == 0x81b2b5u && site == 0x81a850u && frame_size == 3u) {
        cpu->x = 0u;
        SimulateRtlFrame(calls->memory, cpu);
        return 1u;
    }
    if (calls->count == 3u && target == 0x81b057u && site == 0x81ab07u && frame_size == 3u) {
        SimulateRtlFrame(calls->memory, cpu);
        return 1u;
    }
    fprintf(stderr, "unexpected child #%u target=$%06X site=$%06X frame=%u\n",
        calls->count, target, site, frame_size);
    return 0u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned index = 0u; index < 32u; ++index)
        Write16(&bus, ACTION_TABLE + index * 2u, 0xa8a7u);
    Write16(&bus, ACTION_TABLE + 5u * 2u, 0xab07u);
    for (unsigned type = 0u; type < 256u; ++type) {
        const uint16_t target_mask = (uint16_t)((type * 0x0101u) ^ 0x5a5au);
        Calls calls = {&memory, &bus, 0u, (uint8_t)type, 0x20u, target_mask};
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0x97u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        const Lufia2ExecutionResult result = Lufia2BattleDispatchAction(
            &memory, &cpu, Child, &calls);
        const uint8_t selected_type = (uint8_t)(type & 0x1fu);
        const uint32_t expected_pc = selected_type == 5u ? 0x81ab0bu : 0x81a8a7u;
        const unsigned expected_calls = selected_type == 5u ? 3u : 2u;
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != expected_pc ||
            calls.count != expected_calls || Read16(&bus, TARGET_REQUEST) != target_mask ||
            cpu.stack != 0x1ff0u || cpu.program_bank != 0x81u || cpu.data_bank != 0x97u ||
            !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.decimal || cpu.direct_page) {
            fprintf(stderr, "dispatch type=$%02X flow=%u pc=$%06X calls=%u request=$%04X expected=$%04X S=$%04X\n",
                type, result.flow, result.pc, calls.count,
                Read16(&bus, TARGET_REQUEST), target_mask, cpu.stack);
            free(bus.bytes);
            return 1;
        }
    }
    Calls calls = {&memory, &bus, 0u, 1u, 0x82u, 0x1234u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    Write(&bus, 0x000fu, 0x20u);
    const Lufia2ExecutionResult skipped = Lufia2BattleDispatchAction(
        &memory, &cpu, Child, &calls);
    if (skipped.flow != LUFIA2_EXECUTION_RETURNED || skipped.pc != 0x81a8a7u ||
        calls.count != 3u || Read16(&bus, TARGET_REQUEST) != 0x1234u ||
        cpu.stack != 0x1ff0u || cpu.program_bank != 0x81u || cpu.data_bank != 0x97u) {
        fprintf(stderr, "no-turn status route flow=%u pc=$%06X calls=%u request=$%04X\n",
            skipped.flow, skipped.pc, calls.count, Read16(&bus, TARGET_REQUEST));
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    puts("battle action dispatch request: 256 type bytes select synthetic rows plus table-listed type 5 Continue handler; no-turn status takes actual Skip handler; request forwarded and caller state restored");
    return 0;
}
