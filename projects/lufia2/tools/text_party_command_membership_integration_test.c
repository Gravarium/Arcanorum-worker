#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "lufia2/party.h"
#include "text/text_internal.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Keep the real command/menu/list path; replace only the render-heavy rebuild child. */
#define Lufia2FieldRebuildPartyActors Lufia2TestFieldRebuildPartyActors
Lufia2ExecutionResult Lufia2TestFieldRebuildPartyActors(
    const Lufia2Memory *memory, Lufia2CpuState *cpu,
    Lufia2PushedChildCall child, void *context);
#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_party_commands.c"
#undef Lufia2FieldRebuildPartyActors

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    MENU_COUNT = 0x0a7au,
    MENU_IDS = 0x0a7bu,
    MENU_POINTERS = 0x0a80u,
    CHARACTER_TABLE = 0x859ebau,
    SCRIPT_OPERAND = 0x808100u,
    ADD_HANDLER = 0xa5c8u,
    REMOVE_HANDLER = 0xa5ffu
};

typedef struct Bus { uint8_t *bytes; } Bus;
static unsigned g_rebuild_calls;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[Canonical(address)] |
        ((uint16_t)bus->bytes[Canonical(address + 1u)] << 8));
}

Lufia2ExecutionResult Lufia2TestFieldRebuildPartyActors(
    const Lufia2Memory *memory, Lufia2CpuState *cpu,
    Lufia2PushedChildCall child, void *context) {
    (void)memory;
    (void)cpu;
    (void)child;
    (void)context;
    ++g_rebuild_calls;
    return ExecutionReturned(0x8482cfu);
}

static int RunCommand(const Lufia2Memory *memory, Lufia2CpuState *cpu,
                      uint16_t handler, uint8_t operand) {
    cpu->y = 0x8100u;
    Write(memory->context, SCRIPT_OPERAND, operand);
    const uint32_t next = Lufia2TextExecutePartyCommand(memory, cpu, handler);
    return next == LUFIA2_TEXT_COMMAND_NEXT && cpu->y == 0x8101u &&
        cpu->stack == 0x1ff0u && cpu->program_bank == 0x80u;
}

static int RunFullMenuAdd(unsigned scene_count) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[WRAM + MENU_COUNT] = 4u;
    for (unsigned slot = 0u; slot < 4u; ++slot)
        bus.bytes[WRAM + MENU_IDS + slot] = (uint8_t)(slot + 1u);
    for (unsigned slot = 0u; slot < 5u; ++slot)
        bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + slot] =
            slot < scene_count ? (uint8_t)(slot + 1u) : 0xffu;
    g_rebuild_calls = 0u;

    int ok = RunCommand(&memory, &cpu, ADD_HANDLER, 6u) &&
        bus.bytes[WRAM + MENU_COUNT] == 4u && g_rebuild_calls == 1u;
    for (unsigned slot = 0u; slot < 4u; ++slot)
        ok = ok && bus.bytes[WRAM + MENU_IDS + slot] == slot + 1u;
    if (scene_count == 4u) {
        for (unsigned slot = 0u; slot < 4u; ++slot)
            ok = ok && bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + slot] == slot + 1u;
        ok = ok && bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + 4u] == 6u;
    } else {
        ok = ok && bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS] == 6u;
        for (unsigned slot = 1u; slot < 5u; ++slot)
            ok = ok && bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + slot] == slot + 1u;
    }
    if (!ok)
        fprintf(stderr,
                "full-menu add scene-count=%u count=%u menu=[%02X,%02X,%02X,%02X] scene=[%02X,%02X,%02X,%02X,%02X] rebuild=%u\n",
                scene_count, bus.bytes[WRAM + MENU_COUNT],
                bus.bytes[WRAM + MENU_IDS], bus.bytes[WRAM + MENU_IDS + 1u],
                bus.bytes[WRAM + MENU_IDS + 2u], bus.bytes[WRAM + MENU_IDS + 3u],
                bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS],
                bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + 1u],
                bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + 2u],
                bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + 3u],
                bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + 4u], g_rebuild_calls);
    free(bus.bytes);
    return ok;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[WRAM + MENU_COUNT] = 1u;
    bus.bytes[WRAM + MENU_IDS] = 1u;
    for (unsigned slot = 1u; slot < 4u; ++slot)
        bus.bytes[WRAM + MENU_IDS + slot] = 0xffu;
    bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS] = 1u;
    for (unsigned slot = 1u; slot < 5u; ++slot)
        bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + slot] = 0xffu;
    Write16(&bus, CHARACTER_TABLE + 2u, 0x1000u);
    Write16(&bus, CHARACTER_TABLE + 4u, 0x1100u);

    int ok = RunCommand(&memory, &cpu, ADD_HANDLER, 2u) &&
        bus.bytes[WRAM + MENU_COUNT] == 2u &&
        bus.bytes[WRAM + MENU_IDS] == 1u && bus.bytes[WRAM + MENU_IDS + 1u] == 2u &&
        Read16(&bus, WRAM + MENU_POINTERS) == 0x1000u &&
        Read16(&bus, WRAM + MENU_POINTERS + 2u) == 0x1100u &&
        bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS] == 1u &&
        bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + 1u] == 2u &&
        bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + 2u] == 0xffu &&
        g_rebuild_calls == 1u;

    ok = ok && RunCommand(&memory, &cpu, REMOVE_HANDLER, 1u) &&
        bus.bytes[WRAM + MENU_COUNT] == 1u &&
        bus.bytes[WRAM + MENU_IDS] == 2u && bus.bytes[WRAM + MENU_IDS + 1u] == 0xffu &&
        Read16(&bus, WRAM + MENU_POINTERS) == 0x1100u &&
        bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS] == 2u &&
        bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + 1u] == 0xffu &&
        g_rebuild_calls == 2u;
    if (!ok)
        fprintf(stderr,
                "party integration failed: count=%u menu=[%02X,%02X] scene=[%02X,%02X,%02X] rebuilds=%u\n",
                bus.bytes[WRAM + MENU_COUNT], bus.bytes[WRAM + MENU_IDS],
                bus.bytes[WRAM + MENU_IDS + 1u],
                bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS],
                bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + 1u],
                bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + 2u], g_rebuild_calls);
    free(bus.bytes);
    if (!ok || !RunFullMenuAdd(4u) || !RunFullMenuAdd(5u)) return 1;
    puts("text party membership integration: add/remove plus full-menu append and full-scene slot-0 overwrite passed");
    return 0;
}
