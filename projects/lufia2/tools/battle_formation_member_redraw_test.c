#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_commands.c"

enum { BUS_SIZE = 1 << 24, MEMBER_COUNT = 4u, STAGE_STRIDE = 13u };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct DrawTrace {
    const Lufia2Memory *memory;
    uint32_t targets[MEMBER_COUNT];
    uint32_t sites[MEMBER_COUNT];
    uint8_t inputs[MEMBER_COUNT];
    unsigned calls;
} DrawTrace;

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

static uint8_t DrawChild(void *context, Lufia2CpuState *cpu, uint32_t target,
                         uint32_t site, uint8_t frame_size) {
    DrawTrace *trace = context;
    if (trace->calls >= MEMBER_COUNT || target != 0x81bbe0u ||
        site != 0x81ca48u || frame_size != 2u)
        return 0u;
    trace->targets[trace->calls] = target;
    trace->sites[trace->calls] = site;
    trace->inputs[trace->calls] = (uint8_t)cpu->accumulator;
    ++trace->calls;
    SimulateRtsFrame(trace->memory, cpu);
    return 1u;
}

static uint32_t WramAddress7e(uint16_t address) {
    return 0x7e0000u | address;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint8_t party_ids[MEMBER_COUNT] = {3u, 1u, 6u, 2u};
    uint8_t member_values[256];
    for (unsigned id = 0u; id < 256u; ++id)
        member_values[id] = (uint8_t)(0x40u ^ (id * 13u));
    for (unsigned slot = 0u; slot < MEMBER_COUNT; ++slot) {
        bus.bytes[WramAddress7e((uint16_t)(WRAM_BATTLE_PARTY_IDS + slot))] = party_ids[slot];
        bus.bytes[WramAddress7e((uint16_t)(FORMATION_MEMBER_VALUES + party_ids[slot]))] =
            member_values[party_ids[slot]];
    }
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.direct_page = 0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    FormationStageMembers(&memory, &cpu);
    if (cpu.stack != 0x1ff0u || cpu.x != 52u || cpu.y != 4u) {
        fprintf(stderr, "formation staging CPU mismatch: S=$%04X X=$%04X Y=$%04X\n",
                cpu.stack, cpu.x, cpu.y);
        free(bus.bytes);
        return 1;
    }
    for (unsigned slot = 0u; slot < MEMBER_COUNT; ++slot) {
        const uint8_t staged = bus.bytes[WramAddress7e((uint16_t)(
            FORMATION_MEMBER_STAGE + slot * STAGE_STRIDE))];
        if (staged != member_values[party_ids[slot]]) {
            fprintf(stderr, "formation stage mismatch at slot %u: got $%02X expected $%02X\n",
                    slot, staged, member_values[party_ids[slot]]);
            free(bus.bytes);
            return 1;
        }
    }

    DrawTrace trace = {.memory = &memory, .calls = 0u};
    BattleContext battle = BattleContextCreate(&memory, &cpu, DrawChild, &trace, 0x81u);
    if (!FormationDrawMembers(&battle) || trace.calls != MEMBER_COUNT || cpu.stack != 0x1ff0u) {
        fprintf(stderr, "formation draw loop mismatch: calls=%u S=$%04X\n",
                trace.calls, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    for (unsigned slot = 0u; slot < MEMBER_COUNT; ++slot) {
        if (trace.inputs[slot] != slot) {
            fprintf(stderr, "formation draw order mismatch at %u: input=$%02X\n",
                    slot, trace.inputs[slot]);
            free(bus.bytes);
            return 1;
        }
    }
    free(bus.bytes);
    puts("battle formation member redraw: four staged party values and four ordered member-child calls passed");
    return 0;
}
