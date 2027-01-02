#include "core/cpu_internal.h"
#include "lufia2/board_game.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define Lufia2BoardGameCreditPayoutStep Lufia2TestBoardGameCreditPayoutStep
#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/menu/board_game_results.c"
#undef Lufia2BoardGameCreditPayoutStep

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    BALANCE = WRAM | (WRAM_MENU_EXCHANGE_BALANCE & 0xffffu),
    PAYOUT_STEP = WRAM_SPECIAL_MENU_PAYOUT_STEP
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

typedef struct ChildState {
    unsigned calls;
    uint32_t target;
    uint32_t site;
    uint8_t frame_size;
} ChildState;

static uint8_t ReturnChild(void *context, Lufia2CpuState *cpu,
                           uint32_t target, uint32_t site,
                           uint8_t frame_size) {
    ChildState *child = context;
    ++child->calls;
    child->target = target;
    child->site = site;
    child->frame_size = frame_size;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return 1u;
}

static Lufia2CpuState InitCpu(void) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    return cpu;
}

static void Store24(Bus *bus, uint32_t address, uint32_t value) {
    for (unsigned i = 0u; i < 3u; ++i)
        bus->bytes[address + i] = (uint8_t)(value >> (i * 8u));
}

static uint32_t Load24(const Bus *bus, uint32_t address) {
    return (uint32_t)bus->bytes[address] |
           ((uint32_t)bus->bytes[address + 1u] << 8) |
           ((uint32_t)bus->bytes[address + 2u] << 16);
}

static int CheckCase(Bus *bus, const Lufia2Memory *memory,
                     uint32_t balance, uint16_t step,
                     uint32_t expected, const char *name) {
    for (unsigned i = 0u; i < 0x10000u; ++i) bus->bytes[WRAM + i] = 0u;
    Store24(bus, BALANCE, balance);
    bus->bytes[PAYOUT_STEP] = (uint8_t)step;
    bus->bytes[PAYOUT_STEP + 1u] = (uint8_t)(step >> 8);
    Lufia2CpuState cpu = InitCpu();
    ChildState child = {0};
    const Lufia2ExecutionResult result = Lufia2TestBoardGameCreditPayoutStep(
        memory, &cpu, ReturnChild, &child);
    const uint32_t actual = Load24(bus, BALANCE);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x84a454u ||
        actual != expected || child.calls != 1u || child.target != 0x84a607u ||
        child.site != 0x84a427u || child.frame_size != 2u ||
        cpu.stack != 0x1ff0u || cpu.program_bank != 0x84u ||
        cpu.data_bank != 0x7eu || cpu.accumulator_is_8_bit != 1u ||
        cpu.index_is_8_bit != 0u) {
        fprintf(stderr,
                "%s mismatch: flow=%u pc=$%06X balance=$%06X expected=$%06X "
                "calls=%u stack=$%04X\n",
                name, result.flow, result.pc, actual, expected, child.calls,
                cpu.stack);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;

    checks += (unsigned)CheckCase(&bus, &memory, 0x123456u, 0x0102u,
                                  0x123558u, "ordinary add");
    checks += (unsigned)CheckCase(&bus, &memory, 0x12ffffu, 0x0001u,
                                  0x130000u, "low-word carry");
    checks += (unsigned)CheckCase(&bus, &memory, 0x980080u, 0u,
                                  0x980080u, "threshold below low-word cap");
    checks += (unsigned)CheckCase(&bus, &memory, 0x989700u, 0u,
                                  0x98967fu, "threshold clamps above low-word cap");
    checks += (unsigned)CheckCase(&bus, &memory, 0x999700u, 0u,
                                  0x99967fu, "higher byte preserves high byte");
    checks += (unsigned)CheckCase(&bus, &memory, 0xffffffu, 1u,
                                  0x000000u, "24-bit carry wraps high byte");

    free(bus.bytes);
    if (checks != 6u) {
        fprintf(stderr, "board-game payout step: %u/6 cases passed\n", checks);
        return 1;
    }
    printf("board-game payout step: %u source cases passed (24-bit add, carry, clamp boundary, byte wrap)\n",
           checks);
    return 0;
}
