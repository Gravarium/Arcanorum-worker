#include "core/cpu_internal.h"
#include "lufia2/card_table.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/menu/card_table_regular_outcome.c"

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    SELECTION = WRAM_CARD_TABLE_SELECTION_ACTIVE,
    SYMBOL_ROWS = WRAM_POKER_STAKE_SPRITE_ORIGIN + 7u,
    MATCH_TYPES = WRAM_POKER_RANK_ORDER + 5u,
    MATCH_SYMBOLS = WRAM_CARD_TABLE_MATCH_VALUES,
    PENDING_MODE = WRAM_CARD_TABLE_PENDING_WORDS + 2u,
    VARIANT = WRAM_CARD_TABLE_VARIANT_FLAGS,
    SAVED_VARIANT = WRAM | ((WRAM_BOARD_GAME_LINE_TOTALS + 10u) & 0xffffu),
    REFRESH_TIMER = WRAM | OUTCOME_REFRESH_TIMER,
    COUNTDOWN = WRAM_CARD_TABLE_ROUND_COUNTDOWN,
    SONG = WRAM_CARD_TABLE_STATE_71AC,
    SPECIAL_COUNTDOWN = WRAM_CARD_TABLE_SPECIAL_ROUND_COUNTDOWN,
    SPECIAL_VALUE = WRAM_CARD_TABLE_STATE_7178,
    EXPECTED_RANDOM = 1u,
    EXPECTED_SETUP_SERVICES = 3u,
    EXPECTED_ANIMATION_SERVICES = 420u,
    EXPECTED_CHILDREN = EXPECTED_RANDOM + EXPECTED_SETUP_SERVICES +
        EXPECTED_ANIMATION_SERVICES
};

typedef struct Bus { uint8_t *bytes; } Bus;

typedef struct ChildState {
    unsigned calls;
    unsigned random_calls;
    unsigned setup_calls;
    unsigned animation_calls;
    unsigned bad;
} ChildState;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) &&
        offset < 0x2000u)
        return WRAM + offset;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static void Store16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static uint16_t Load16(const Bus *bus, uint32_t address) {
    return (uint16_t)((uint16_t)bus->bytes[address] |
                      ((uint16_t)bus->bytes[address + 1u] << 8));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    const unsigned ordinal = child->calls++;
    uint32_t expected_target;
    uint32_t expected_site;
    uint8_t expected_frame;
    uint16_t expected_a;
    if (ordinal == 0u) {
        expected_target = 0x808299u;
        expected_site = 0x84e535u;
        expected_frame = 3u;
        expected_a = 6u;
        ++child->random_calls;
    } else if (ordinal <= 3u) {
        static const uint32_t targets[3] = {0x84a60cu, 0x84f01au, 0x84e9b1u};
        static const uint32_t sites[3] = {0x84e555u, 0x84e558u, 0x84e55bu};
        const unsigned index = ordinal - 1u;
        expected_target = targets[index];
        expected_site = sites[index];
        expected_frame = 2u;
        expected_a = 0x25u;
        ++child->setup_calls;
    } else {
        expected_target = 0x84a5a8u;
        expected_site = 0x84e561u;
        expected_frame = 2u;
        expected_a = (uint16_t)(EXPECTED_ANIMATION_SERVICES -
                                (ordinal - 4u));
        ++child->animation_calls;
    }
    if (target != expected_target || site != expected_site ||
        frame_size != expected_frame || cpu->accumulator != expected_a ||
        cpu->program_bank != 0x84u || cpu->accumulator_is_8_bit ||
        cpu->index_is_8_bit || cpu->direct_page || cpu->decimal ||
        cpu->stack < frame_size) {
        child->bad = 1u;
        return 0u;
    }
    if (ordinal == 0u) cpu->accumulator = 2u;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    cpu->program_bank = (uint8_t)(site >> 16);
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned i = 0u; i < 0x10000u; ++i) bus.bytes[WRAM + i] = 0u;
    Store16(&bus, SELECTION, 1u);
    Store16(&bus, SYMBOL_ROWS, 0u);
    Store16(&bus, MATCH_TYPES, 2u);
    Store16(&bus, MATCH_SYMBOLS, 1u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    ChildState child = {0u, 0u, 0u, 0u, 0u};
    const Lufia2ExecutionResult result = Lufia2CardTableEvaluateMatches(
        &memory, &cpu, Child, &child);
    const int state_ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x84e51au && Load16(&bus, PENDING_MODE) == 2u &&
        Load16(&bus, WRAM | OUTCOME_AMOUNT) == 15u &&
        Load16(&bus, VARIANT) == 12u && Load16(&bus, SAVED_VARIANT) == 12u &&
        Load16(&bus, REFRESH_TIMER) == 1u && Load16(&bus, COUNTDOWN) == 6u &&
        Load16(&bus, SONG) == 0x23u &&
        Load16(&bus, SPECIAL_COUNTDOWN) == 3u &&
        Load16(&bus, SPECIAL_VALUE) == 30u;
    const int child_ok = child.calls == EXPECTED_CHILDREN &&
        child.random_calls == EXPECTED_RANDOM &&
        child.setup_calls == EXPECTED_SETUP_SERVICES &&
        child.animation_calls == EXPECTED_ANIMATION_SERVICES && !child.bad;
    const int cpu_ok = cpu.stack == 0x1ff0u && cpu.program_bank == 0x84u &&
        cpu.data_bank == 0x7eu && !cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit;
    if (!state_ok || !child_ok || !cpu_ok) {
        fprintf(stderr,
                "jackpot setup mismatch: flow=%u pc=$%06X state=%u calls=%u "
                "rng=%u setup=%u animation=%u bad=%u countdown=%u stack=$%04X\n",
                result.flow, result.pc, state_ok, child.calls,
                child.random_calls, child.setup_calls,
                child.animation_calls, child.bad, Load16(&bus, COUNTDOWN),
                cpu.stack);
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    printf("card-table jackpot-round setup: passed (state, one RNG draw, three setup services, 420 animation waits)\n");
    return 0;
}
