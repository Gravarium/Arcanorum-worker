#include "core/cpu_internal.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, ACTIVE_ACTOR = 0x7e1000u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Calls {
    const Lufia2Memory *memory;
    Bus *bus;
    unsigned count, slot, random, name, phrase;
    unsigned save, display, clear, restore, sync, queue, sprites, input, other;
    unsigned return_index;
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

static int IsSite(uint32_t site, uint16_t a, uint16_t b, uint16_t c) {
    const uint16_t offset = (uint16_t)site;
    return offset == a || offset == b || offset == c;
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
    } else if (target == 0x81b2dbu && IsSite(site, 0x8fc4u, 0x8fefu, 0x901au)) {
        ++calls->slot;
        cpu->x = 0x1000u;
    } else if (target == 0x808299u && IsSite(site, 0x8fcbu, 0x8ff6u, 0x9021u)) {
        if ((uint8_t)cpu->accumulator != 7u) return 0u;
        ++calls->random;
        LoadA8(cpu, 4u);
    } else if (target == 0x859150u && IsSite(site, 0x8fdbu, 0x9006u, 0x9031u)) {
        ++calls->name;
    } else if (target == 0x859173u && IsSite(site, 0x8fe1u, 0x900cu, 0x9037u)) {
        static const uint8_t phrase_for_site[3] = { 1u, 3u, 5u };
        unsigned i = (uint16_t)site == 0x8fe1u ? 0u :
                     ((uint16_t)site == 0x900cu ? 1u : 2u);
        if ((uint8_t)cpu->accumulator != phrase_for_site[i]) return 0u;
        ++calls->phrase;
    } else if (target == 0x859aaau) {
        ++calls->save;
    } else if (target == 0x8595feu) {
        ++calls->display;
    } else if (target == 0x859671u) {
        ++calls->clear;
    } else if (target == 0x859abcu) {
        static const uint8_t returned_a[3] = { 0x18u, 0x08u, 0x00u };
        if (calls->return_index >= 3u) return 0u;
        const uint8_t expected_status[3] = { 0x18u, 0x08u, 0x00u };
        if (calls->bus->bytes[ACTIVE_ACTOR + 0x0fu] !=
            expected_status[calls->return_index]) return 0u;
        LoadA8(cpu, returned_a[calls->return_index++]);
        ++calls->restore;
    } else if (target == 0x858a2fu) {
        ++calls->sprites;
    } else if (target == 0x85ec81u) {
        ++calls->input;
    } else if (target == 0x8591a1u) {
        ++calls->sync;
    } else if (target == 0x859bdau) {
        ++calls->queue;
    } else {
        ++calls->other;
    }
    SimulateRtlFrame(calls->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    Calls calls = { .memory = &memory, .bus = &bus };
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[0u] = 0u;
    bus.bytes[1u] = 0x10u;
    bus.bytes[ACTIVE_ACTOR + 0x0fu] = 0x38u;

    const Lufia2ExecutionResult result = Lufia2BattleRecoverStatuses(
        &memory, &cpu, Child, &calls);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x858f89u &&
        calls.count == 337u && calls.slot == 3u && calls.random == 3u &&
        calls.name == 3u && calls.phrase == 3u && calls.save == 3u &&
        calls.display == 3u && calls.clear == 3u && calls.restore == 3u &&
        calls.sync == 3u && calls.queue == 3u && calls.sprites == 141u &&
        calls.input == 141u && calls.other == 3u && calls.return_index == 3u &&
        bus.bytes[ACTIVE_ACTOR + 0x0fu] == 0u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit && !cpu.decimal && !cpu.direct_page;
    if (!ok) {
        fprintf(stderr, "multistatus recovery flow=%u pc=$%06X calls=%u cure=%u/%u/%u UI=%u/%u/%u/%u frames=%u/%u status=$%02X\n",
                (unsigned)result.flow, result.pc, calls.count, calls.slot, calls.random,
                calls.name, calls.save, calls.display, calls.clear, calls.restore,
                calls.sprites, calls.input, bus.bytes[ACTIVE_ACTOR + 0x0fu]);
    }
    free(bus.bytes);
    if (!ok) return 1;
    puts("battle multistatus recovery: three ordered cure branches clear $20/$10/$08 using returned-A continuation");
    return 0;
}
