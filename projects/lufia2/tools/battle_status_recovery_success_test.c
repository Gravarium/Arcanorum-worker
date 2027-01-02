#include "core/cpu_internal.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, ACTIVE_ACTOR = 0x7e1000u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Calls {
    const Lufia2Memory *memory;
    unsigned count, random_calls, slot_calls, name_calls, phrase_calls;
    unsigned save_calls, display_calls, clear_calls, restore_calls;
    unsigned sprite_calls, input_calls, sync_calls, queue_calls, other_calls;
} Calls;

static uint32_t Physical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (offset < 0x2000u && (bank < 0x40u || (bank >= 0x80u && bank < 0xc0u)))
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Physical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Physical(address)] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Calls *calls = context;
    if (frame_size != 3u) return 0u;
    ++calls->count;
    if (target == 0x85d9c9u && site == 0x858f90u) {
        cpu->x = 0xf60cu;
    } else if (target == 0x81b2b5u && site == 0x858fa7u) {
        cpu->x = (uint8_t)cpu->accumulator == 0x10u ? 0x1000u : 0u;
    } else if (target == 0x81b2dbu && site == 0x858fc4u) {
        if ((uint8_t)cpu->accumulator != 0x10u) return 0u;
        ++calls->slot_calls;
        cpu->x = 0x1000u;
    } else if (target == 0x808299u && site == 0x858fcbu) {
        if ((uint8_t)cpu->accumulator != 7u) return 0u;
        ++calls->random_calls;
        LoadA8(cpu, 4u); /* source cures only on scaled result 4 */
    } else if (target == 0x859150u && site == 0x858fdbu) {
        ++calls->name_calls;
    } else if (target == 0x859173u && site == 0x858fe1u) {
        if ((uint8_t)cpu->accumulator != 1u) return 0u;
        ++calls->phrase_calls;
    } else if (target == 0x859aaau) {
        ++calls->save_calls;
    } else if (target == 0x8595feu) {
        ++calls->display_calls;
    } else if (target == 0x859671u) {
        ++calls->clear_calls;
    } else if (target == 0x859abcu) {
        ++calls->restore_calls;
        LoadA8(cpu, 0u); /* returned A controls later recovery-mask BIT checks */
    } else if (target == 0x81bae8u) {
        ++calls->other_calls;
    } else if (target == 0x858a2fu) {
        ++calls->sprite_calls;
    } else if (target == 0x85ec81u) {
        ++calls->input_calls;
    } else if (target == 0x8591a1u) {
        ++calls->sync_calls;
    } else if (target == 0x859bdau) {
        ++calls->queue_calls;
    } else {
        ++calls->other_calls;
    }
    SimulateRtlFrame(calls->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    Calls calls = { .memory = &memory };
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[0u] = 0u;
    bus.bytes[1u] = 0x10u;
    bus.bytes[ACTIVE_ACTOR + 0x0fu] = 0x20u;

    const Lufia2ExecutionResult result = Lufia2BattleRecoverStatuses(
        &memory, &cpu, Child, &calls);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x858f89u &&
        calls.random_calls == 1u && calls.slot_calls == 1u && calls.name_calls == 1u &&
        calls.phrase_calls == 1u && calls.save_calls == 1u && calls.display_calls == 1u &&
        calls.clear_calls == 1u && calls.restore_calls == 1u &&
        calls.sprite_calls == 47u && calls.input_calls == 47u &&
        calls.sync_calls == 1u && calls.queue_calls == 1u && calls.count == 127u &&
        bus.bytes[ACTIVE_ACTOR + 0x0fu] == 0u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit && !cpu.decimal && !cpu.direct_page;
    if (!ok) {
        fprintf(stderr, "recovery success flow=%u pc=$%06X calls=%u rng=%u slot=%u name=%u phrase=%u ui=%u/%u/%u/%u status=$%02X\n",
                (unsigned)result.flow, result.pc, calls.count, calls.random_calls,
                calls.slot_calls, calls.name_calls, calls.phrase_calls, calls.save_calls,
                calls.display_calls, calls.clear_calls, calls.restore_calls,
                bus.bytes[ACTIVE_ACTOR + 0x0fu]);
    }
    free(bus.bytes);
    if (!ok) return 1;
    puts("battle status recovery success: synthetic roll 4 clears $20 and traverses status update message services");
    return 0;
}
