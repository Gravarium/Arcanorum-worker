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
    CHANGED_DIGITS = WRAM_CARD_TABLE_PAYOUT_VALUE,
    FIRST_MOVEMENT = WRAM_CARD_TABLE_FIRST_NUMBER_MOVEMENT,
    FIRST_PENDING = WRAM_CARD_TABLE_FIRST_NUMBER_PENDING,
    PENDING_MODE = WRAM_CARD_TABLE_PENDING_WORDS + 2u,
    RANDOM_MODE = WRAM_CARD_TABLE_RANDOM_SELECTION + 2u,
    SPECIAL_COUNTDOWN = WRAM_CARD_TABLE_SPECIAL_ROUND_COUNTDOWN,
    VARIANT = WRAM_CARD_TABLE_VARIANT_FLAGS,
    SAVED_VARIANT = WRAM | ((WRAM_BOARD_GAME_LINE_TOTALS + 10u) & 0xffffu),
    COUNTDOWN = WRAM_CARD_TABLE_ROUND_COUNTDOWN,
    ROUNDS = WRAM_CARD_TABLE_ROUND_TOTAL,
    NUMBER = WRAM_CARD_TABLE_PAYOUT_INDEX,
    NUMBER_SLOT = WRAM_CARD_TABLE_PAYOUT_STATE,
    SONG = WRAM_CARD_TABLE_STATE_71AC,
    CALL_COUNT = 2u
};

typedef struct Bus { uint8_t *bytes; } Bus;

typedef struct ChildState {
    unsigned calls;
    unsigned bad;
} ChildState;

static const uint32_t g_sites[CALL_COUNT] = {0x84e59au, 0x84e5a9u};
static const uint32_t g_targets[CALL_COUNT] = {0x84eb36u, 0x84ebdbu};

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
    const unsigned index = child->calls++;
    if (index >= CALL_COUNT || site != g_sites[index] ||
        target != g_targets[index] || frame_size != 2u ||
        cpu->program_bank != 0x84u || cpu->accumulator_is_8_bit ||
        cpu->index_is_8_bit || cpu->direct_page || cpu->decimal ||
        cpu->stack < frame_size) {
        child->bad = 1u;
        return 0u;
    }
    if ((index == 0u && cpu->accumulator != 0u) ||
        (index == 1u && cpu->accumulator != 1u))
        child->bad = 1u;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    cpu->program_bank = (uint8_t)(site >> 16);
    return child->bad ? 0u : 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned i = 0u; i < 0x10000u; ++i) bus.bytes[WRAM + i] = 0u;

    Store16(&bus, SELECTION, 1u);
    Store16(&bus, SYMBOL_ROWS, 0u);
    Store16(&bus, MATCH_TYPES, 2u);
    Store16(&bus, MATCH_SYMBOLS, 2u);
    Store16(&bus, CHANGED_DIGITS, 0x4abcu);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    ChildState child = {0u, 0u};

    const Lufia2ExecutionResult result = Lufia2CardTableEvaluateMatches(
        &memory, &cpu, Child, &child);
    const int state_ok =
        result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x84e51au &&
        Load16(&bus, WRAM | OUTCOME_AMOUNT) == 15u &&
        Load16(&bus, PENDING_MODE) == 1u &&
        Load16(&bus, SPECIAL_COUNTDOWN) == 1u &&
        Load16(&bus, RANDOM_MODE) == 1u &&
        Load16(&bus, VARIANT) == 2u &&
        Load16(&bus, SAVED_VARIANT) == 2u &&
        Load16(&bus, COUNTDOWN) == 6u &&
        Load16(&bus, ROUNDS) == 6u &&
        Load16(&bus, NUMBER) == 6u &&
        Load16(&bus, NUMBER_SLOT) == 0u &&
        Load16(&bus, WRAM | 0x00000eu) == 8u &&
        Load16(&bus, FIRST_MOVEMENT) == 0x4abcu &&
        Load16(&bus, FIRST_PENDING) == 1u &&
        Load16(&bus, SONG) == 0x24u;
    const int cpu_ok = cpu.stack == 0x1ff0u && cpu.program_bank == 0x84u &&
        cpu.data_bank == 0x7eu && !cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && child.calls == CALL_COUNT && !child.bad;
    const uint16_t actual_amount = Load16(&bus, WRAM | OUTCOME_AMOUNT);
    const uint16_t actual_mode = Load16(&bus, PENDING_MODE);
    const uint16_t actual_variant = Load16(&bus, VARIANT);
    const uint16_t actual_countdown = Load16(&bus, COUNTDOWN);
    const uint16_t actual_song = Load16(&bus, SONG);
    if (!state_ok || !cpu_ok) {
        fprintf(stderr,
                "bonus-round setup mismatch: flow=%u pc=$%06X calls=%u bad=%u "
                "amount=%u mode=%u spec=%u rnd=%u variant=%u saved=%u "
                "countdown=%u rounds=%u number=%u slot=%u dp14=%u "
                "movement=$%04X pending=%u song=%u stack=$%04X\n",
                result.flow, result.pc, child.calls, child.bad,
                actual_amount, actual_mode, Load16(&bus, SPECIAL_COUNTDOWN),
                Load16(&bus, RANDOM_MODE), actual_variant,
                Load16(&bus, SAVED_VARIANT), actual_countdown,
                Load16(&bus, ROUNDS), Load16(&bus, NUMBER),
                Load16(&bus, NUMBER_SLOT), Load16(&bus, WRAM | 0x00000eu),
                Load16(&bus, FIRST_MOVEMENT), Load16(&bus, FIRST_PENDING),
                actual_song, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    printf("card-table bonus-round setup: passed (mode/state writes and two ordered animation children)\n");
    return 0;
}
