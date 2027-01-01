#include "core/cpu_internal.h"
#include "lufia2/card_table.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/menu/card_table_outcome.c"

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    BALANCE = WRAM | (WRAM_MENU_EXCHANGE_BALANCE & 0xffffu),
    STAKE = WRAM | ((WRAM_BOARD_GAME_LINE_TOTALS + 4u) & 0xffffu),
    TEXT_MODE = WRAM | (WRAM_MENU_DRAW_MODE & 0xffffu),
    TEXT_BANK_DP = WRAM | 0x5fu
};

typedef struct Bus { uint8_t *bytes; } Bus;

typedef struct ChildState {
    unsigned calls;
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
    ++child->calls;
    if (child->calls != 1u || target != 0x808878u || site != 0x84f787u ||
        frame_size != 3u || cpu->x != 0x3694u || cpu->y != 0xf945u ||
        cpu->accumulator_is_8_bit || cpu->index_is_8_bit || cpu->decimal) {
        child->bad = 1u;
        return 0u;
    }
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    cpu->program_bank = (uint8_t)(site >> 16);
    return 1u;
}

static Lufia2CpuState InitCpu(void) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    return cpu;
}

static int CheckCase(Bus *bus, const Lufia2Memory *memory,
                     uint16_t balance_low, uint16_t balance_high,
                     uint16_t stake, uint16_t expected_low,
                     uint16_t expected_high, uint16_t expected_result,
                     unsigned expected_child_calls, const char *name) {
    for (unsigned i = 0u; i < 0x10000u; ++i) bus->bytes[WRAM + i] = 0u;
    Store16(bus, BALANCE, balance_low);
    Store16(bus, BALANCE + 2u, balance_high);
    Store16(bus, STAKE, stake);
    bus->bytes[TEXT_MODE] = 0xa5u;
    bus->bytes[TEXT_BANK_DP] = 0x5au;
    Lufia2CpuState cpu = InitCpu();
    ChildState child = {0u, 0u};
    const Lufia2ExecutionResult result = Lufia2CardTableTryPayStake(
        memory, &cpu, Child, &child);
    const uint16_t actual_low = Load16(bus, BALANCE);
    const uint16_t actual_high = Load16(bus, BALANCE + 2u);
    const uint32_t expected_pc = expected_child_calls ? 0x84f78eu : 0x84f769u;
    const uint8_t expected_text_mode = expected_child_calls ? 0x30u : 0xa5u;
    const uint8_t expected_text_bank = expected_child_calls ? 0x84u : 0x5au;
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != expected_pc ||
        cpu.accumulator != expected_result || actual_low != expected_low ||
        actual_high != expected_high || child.calls != expected_child_calls ||
        child.bad || bus->bytes[TEXT_MODE] != expected_text_mode ||
        bus->bytes[TEXT_BANK_DP] != expected_text_bank ||
        cpu.stack != 0x1ff0u || cpu.program_bank != 0x84u ||
        cpu.data_bank != 0x7eu || cpu.accumulator_is_8_bit ||
        cpu.index_is_8_bit) {
        fprintf(stderr,
                "%s mismatch: flow=%u pc=$%06X balance=$%04X:$%04X "
                "A=$%04X child=%u mode=$%02X\n",
                name, result.flow, result.pc, actual_high, actual_low,
                cpu.accumulator, child.calls, bus->bytes[TEXT_MODE]);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;

    checks += (unsigned)CheckCase(&bus, &memory, 100u, 0u, 30u, 70u, 0u,
                                  1u, 1u, "ordinary stake payment");
    checks += (unsigned)CheckCase(&bus, &memory, 20u, 1u, 100u,
                                  0xffb0u, 0u, 1u, 1u,
                                  "borrow from nonzero high word");
    checks += (unsigned)CheckCase(&bus, &memory, 100u, 0u, 100u,
                                  0u, 0u, 1u, 1u, "exact balance");
    checks += (unsigned)CheckCase(&bus, &memory, 20u, 0u, 100u,
                                  20u, 0u, 0u, 0u,
                                  "insufficient balance does not mutate low word");

    free(bus.bytes);
    if (checks != 4u) {
        fprintf(stderr, "card-table stake payment: %u/4 cases passed\n", checks);
        return 1;
    }
    printf("card-table stake payment: %u source cases passed (ordinary, borrow, exact and insufficient balance)\n",
           checks);
    return 0;
}
