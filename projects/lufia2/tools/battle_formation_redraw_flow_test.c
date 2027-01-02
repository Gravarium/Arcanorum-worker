#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_commands.c"

enum { BUS_SIZE = 1 << 24, EXPECTED_CALLS = 18u, PARTY_MEMBERS = 4u,
       MEMBER_STRIDE = 13u };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ExpectedCall { uint16_t site; uint32_t target; uint8_t frame_size; } ExpectedCall;
typedef struct Trace {
    const Lufia2Memory *memory;
    unsigned calls;
    unsigned member_draws;
} Trace;

static const ExpectedCall expected[EXPECTED_CALLS] = {
    {0xc9bbu, 0x81e872u, 2u},
    {0xc9beu, 0x81dea9u, 2u},
    {0xc9c1u, BATTLE_ROUTINE_PARTY_WINDOWS, 2u},
    {0xc9ddu, BATTLE_ROUTINE_TILE_BLOCK, 2u},
    {0xc9ddu, BATTLE_ROUTINE_TILE_BLOCK, 2u},
    {0xc9ddu, BATTLE_ROUTINE_TILE_BLOCK, 2u},
    {0xca0bu, BATTLE_ROUTINE_TILE_BLOCK, 2u},
    {0xca10u, 0x859b22u, 3u},
    {0xca14u, 0x859b67u, 3u},
    {0xca1au, BATTLE_ROUTINE_FRAME_INPUT, 3u},
    {0xca3eu, BATTLE_ROUTINE_SYNC_STATUS_MARKERS, 3u},
    {0xca42u, BATTLE_ROUTINE_SPRITES, 3u},
    {0xca48u, 0x81bbe0u, 2u},
    {0xca48u, 0x81bbe0u, 2u},
    {0xca48u, 0x81bbe0u, 2u},
    {0xca48u, 0x81bbe0u, 2u},
    {0xca5bu, BATTLE_ROUTINE_QUEUE_STATUS_SPRITES, 3u},
    {0xca61u, BATTLE_ROUTINE_FRAME_INPUT, 3u},
};

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    if ((address >> 16) == 0u && address < 0x2000u)
        return 0x7e0000u | address;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[Canonical(address)] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    if (trace->calls >= EXPECTED_CALLS ||
        site != (0x810000u | expected[trace->calls].site) ||
        target != expected[trace->calls].target ||
        frame_size != expected[trace->calls].frame_size)
        return 0u;
    if (target == 0x81bbe0u) {
        if ((uint8_t)cpu->accumulator != trace->member_draws)
            return 0u;
        ++trace->member_draws;
    }
    ++trace->calls;
    if (frame_size == 2u) SimulateRtsFrame(trace->memory, cpu);
    else SimulateRtlFrame(trace->memory, cpu);
    return 1u;
}

static uint32_t WramAddress7e(uint16_t address) {
    return 0x7e0000u | address;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint8_t party_ids[PARTY_MEMBERS] = {5u, 2u, 7u, 1u};
    for (unsigned id = 0u; id < 256u; ++id)
        bus.bytes[WramAddress7e((uint16_t)(FORMATION_MEMBER_VALUES + id))] =
            (uint8_t)(0x25u + id * 3u);
    for (unsigned slot = 0u; slot < PARTY_MEMBERS; ++slot)
        bus.bytes[WramAddress7e((uint16_t)(WRAM_BATTLE_PARTY_IDS + slot))] = party_ids[slot];
    bus.bytes[WramAddress7e(DP_BUTTONS_HELD + 1u)] = 0u;
    const uint8_t initial_layout[9] = {0x10u, 0x11u, 0x12u, 0x20u, 0x21u,
                                       0x22u, 0x30u, 0x31u, 0x32u};
    for (unsigned i = 0u; i < sizeof(initial_layout); ++i)
        bus.bytes[FORMATION_LAYOUT + i] = initial_layout[i];
    for (unsigned i = 0u; i < 8u; ++i)
        bus.bytes[FORMATION_CURSOR_POSITIONS + i] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.direct_page = 0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Trace trace = {.memory = &memory, .calls = 0u, .member_draws = 0u};
    BattleContext battle = BattleContextCreate(&memory, &cpu, Child, &trace, 0x81u);

    if (!BattleRedrawFormation(&battle) || trace.calls != EXPECTED_CALLS ||
        trace.member_draws != PARTY_MEMBERS || cpu.stack != 0x1ff0u ||
        bus.bytes[WramAddress7e(BATTLE_SPRITE_REBUILD_REQUEST)] != 0xffu) {
        fprintf(stderr, "formation redraw flow mismatch: calls=%u member_draws=%u S=$%04X rebuild=$%02X\n",
                trace.calls, trace.member_draws, cpu.stack,
                bus.bytes[WramAddress7e(BATTLE_SPRITE_REBUILD_REQUEST)]);
        free(bus.bytes);
        return 1;
    }
    for (unsigned slot = 0u; slot < PARTY_MEMBERS; ++slot) {
        if (bus.bytes[WramAddress7e((uint16_t)(FORMATION_MEMBER_STAGE +
                                  slot * MEMBER_STRIDE))] !=
            (uint8_t)(0x25u + party_ids[slot] * 3u)) {
            fprintf(stderr, "redraw member staging mismatch at slot %u\n", slot);
            free(bus.bytes);
            return 1;
        }
    }
    free(bus.bytes);
    puts("battle formation redraw flow: 18 ordered children, four member draws, staged values and rebuild request passed");
    return 0;
}
