#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, ACTOR_SLOT = 8u, ACTOR_ID = 0x23u };

typedef struct Bus {
    uint8_t *bytes;
    const Lufia2Memory *memory;
    uint16_t scene_result;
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

static void Put16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Bus *bus = context;
    if (frame_size != 3u ||
        (bus->calls == 0u && (target != 0x83ab4fu || site != 0x83bb10u)) ||
        (bus->calls == 1u && (target != 0x80bfe7u || site != 0x83bb1fu)) ||
        bus->calls > 1u) {
        bus->failed = 1u;
        return 0u;
    }
    if (bus->calls == 1u)
        Put16(bus, 0x7e0000u | WRAM_UNK_7E09B7, bus->scene_result);
    ++bus->calls;
    SimulateRtlFrame(bus->memory, cpu);
    return 1u;
}

static int RunCase(Bus *bus, const char *name, uint16_t scene_result,
                   uint8_t actor_state) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->scene_result = scene_result;
    bus->calls = 0u;
    bus->failed = 0u;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.x = ACTOR_SLOT;
    Write(bus, 0x7e0000u | (WRAM_ACTOR_ID + ACTOR_SLOT), ACTOR_ID);
    Write(bus, 0x7e0000u | (WRAM_ACTOR_STATE + ACTOR_SLOT), actor_state);
    const uint8_t before_state = actor_state;

    const Lufia2ExecutionResult result = Lufia2FieldTryActorInteraction(
        &(Lufia2Memory){Read, Write, bus, NULL, NULL}, &cpu, Child, bus);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x83bb75u && cpu.carry && !bus->failed &&
        bus->calls == 2u &&
        Read(bus, 0x7e0000u | WRAM_FIELD_INTERACTION_ACTOR_ID) == ACTOR_ID &&
        Read(bus, 0x7e0000u | WRAM_FIELD_INTERACTION_FACING_ACTOR_ID) == ACTOR_ID &&
        Read(bus, 0x7e0000u | (WRAM_ACTOR_STATE + ACTOR_SLOT)) == before_state &&
        cpu.program_bank == 0x83u && cpu.data_bank == 0x7eu &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.direct_page && !cpu.decimal;
    if (!ok)
        fprintf(stderr, "FAIL %s: flow=%u pc=$%06X carry=%u children=%u failed=%u IDs=$%02X/$%02X state=$%02X PB=$%02X DB=$%02X S=$%04X\n",
                name, result.flow, result.pc, cpu.carry, bus->calls, bus->failed,
                Read(bus, 0x7e0000u | WRAM_FIELD_INTERACTION_ACTOR_ID),
                Read(bus, 0x7e0000u | WRAM_FIELD_INTERACTION_FACING_ACTOR_ID),
                Read(bus, 0x7e0000u | (WRAM_ACTOR_STATE + ACTOR_SLOT)),
                cpu.program_bank, cpu.data_bank, cpu.stack);
    return ok;
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.memory = &memory;

    unsigned passed = 0u;
    passed += (unsigned)RunCase(&bus, "missing Scene row rejects", 0xffffu, 0u);
    passed += (unsigned)RunCase(&bus, "actor state bit 80 rejects", 0x1234u, 0x80u);
    if (passed != 2u) {
        fprintf(stderr, "field actor-interaction reject checks: %u/2 passed\n", passed);
        free(bus.bytes);
        return 1;
    }
    puts("field actor-interaction reject checks: 2 passed (Scene miss and actor-state gate)");
    free(bus.bytes);
    return 0;
}
