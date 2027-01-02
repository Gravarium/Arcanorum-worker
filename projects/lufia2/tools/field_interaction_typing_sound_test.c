#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, ACTOR_SLOT = 8u,
       INTERACTION_TYPING_SOUND = 0x1260u };

typedef struct Bus {
    uint8_t *bytes;
    const Lufia2Memory *memory;
    uint8_t lookup_carry;
    unsigned calls;
    uint8_t failed;
} Bus;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16u);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static uint8_t LookupChild(void *context, Lufia2CpuState *cpu,
                           uint32_t target, uint32_t site, uint8_t frame_size) {
    Bus *bus = context;
    if (target != 0x80bf92u || site != 0x80c1e6u || frame_size != 3u ||
        bus->calls != 0u) {
        bus->failed = 1u;
        return 0u;
    }
    bus->calls++;
    cpu->carry = bus->lookup_carry;
    SimulateRtlFrame(bus->memory, cpu);
    return 1u;
}

static int RunCase(Bus *bus, const char *name, uint8_t actor_id,
                   uint8_t actor_value, uint8_t lookup_carry,
                   uint8_t old_sound, uint8_t expected_sound,
                   unsigned expected_calls) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->lookup_carry = lookup_carry;
    bus->calls = 0u;
    bus->failed = 0u;
    const Lufia2Memory memory = {Read, Write, bus, NULL, NULL};
    bus->memory = &memory;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.x = ACTOR_SLOT;
    Write(bus, DP_ACTOR_SLOT, ACTOR_SLOT);
    Write(bus, 0x7e0000u | WRAM_FIELD_INTERACTION_ACTOR_ID, actor_id);
    Write(bus, 0x7e0000u | (WRAM_UNK_7E1291 + ACTOR_SLOT), actor_value);
    Write(bus, 0x7e0000u | INTERACTION_TYPING_SOUND, old_sound);

    const Lufia2ExecutionResult result = Lufia2FieldSelectInteractionVariant(
        &memory, &cpu, LookupChild, bus);
    const uint8_t got_sound = Read(bus, 0x7e0000u | INTERACTION_TYPING_SOUND);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80c1fcu && got_sound == expected_sound &&
        bus->calls == expected_calls && !bus->failed &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x80u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.direct_page && !cpu.decimal;
    if (!ok)
        fprintf(stderr, "FAIL %s: flow=%u pc=$%06X sound=$%02X expected=$%02X calls=%u/%u failed=%u PB=$%02X DB=$%02X S=$%04X\n",
                name, result.flow, result.pc, got_sound, expected_sound,
                bus->calls, expected_calls, bus->failed, cpu.program_bank,
                cpu.data_bank, cpu.stack);
    return ok;
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    unsigned passed = 0u;
    passed += (unsigned)RunCase(&bus, "FF actor skips lookup", 0xffu,
        0xe0u, 0u, 0x99u, 0x99u, 0u);
    passed += (unsigned)RunCase(&bus, "carry set preserves sound", 0x23u,
        0xe0u, 1u, 0x99u, 0x99u, 1u);
    for (unsigned value = 0u; value < 256u; ++value) {
        const uint8_t actor_value = (uint8_t)value;
        const uint8_t expected = (uint8_t)((actor_value >> 5u) + 0x45u);
        passed += (unsigned)RunCase(&bus, "lookup computes actor sound", 0x23u,
            actor_value, 0u, 0x99u, expected, 1u);
    }
    free(bus.bytes);
    if (passed != 258u) {
        fprintf(stderr, "field interaction typing-sound checks: %u/258 passed\n", passed);
        return 1;
    }
    puts("field interaction typing-sound checks: 258 passed (FF skip, carry preservation, all actor-value bytes)");
    return 0;
}
