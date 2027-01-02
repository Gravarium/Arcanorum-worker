#include "lufia2/system.h"
#include "lufia2/menu.h"
#include "system/wram.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, STAGED_AMOUNT = 0x09f2u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write24(Bus *bus, uint32_t address, uint32_t value) {
    for (unsigned i = 0u; i < 3u; ++i)
        bus->bytes[0x7e0000u | (address + i)] = (uint8_t)(value >> (8u * i));
}

static uint32_t Read24(const Bus *bus, uint32_t address) {
    return (uint32_t)bus->bytes[0x7e0000u | address] |
        ((uint32_t)bus->bytes[0x7e0000u | (address + 1u)] << 8u) |
        ((uint32_t)bus->bytes[0x7e0000u | (address + 2u)] << 16u);
}

static void Prepare(Lufia2CpuState *cpu, uint8_t bank) {
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = bank;
    cpu->data_bank = 0x7eu;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
}

static int MainCase(const char *label, bool add, uint32_t initial,
                    uint16_t amount, uint32_t expected, uint8_t initial_carry) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    Prepare(&cpu, 0x80u);
    cpu.accumulator = amount;
    cpu.carry = initial_carry;
    Write24(&bus, WRAM_GOLD, initial);
    const uint16_t original_stack = cpu.stack;
    const Lufia2ExecutionResult result = add
        ? Lufia2GoldAdd(&memory, &cpu) : Lufia2GoldSpend(&memory, &cpu);
    const uint32_t actual = Read24(&bus, WRAM_GOLD);
    const uint32_t expected_pc = add ? 0x80bf42u : 0x80bf6eu;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == expected_pc && actual == expected &&
        cpu.carry == initial_carry && cpu.stack == original_stack &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu;
    if (!ok) {
        fprintf(stderr, "FAIL %s: got=$%06X expected=$%06X flow=%u pc=$%06X carry=%u/%u stack=$%04X\n",
                label, actual, expected, (unsigned)result.flow, result.pc,
                cpu.carry, initial_carry, cpu.stack);
    }
    free(bus.bytes);
    return ok ? 0 : 1;
}

static int StagedCase(const char *label, bool add, uint32_t initial,
                      uint32_t amount, uint32_t expected) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    Prepare(&cpu, 0x81u);
    Write24(&bus, WRAM_GOLD, initial);
    Write24(&bus, STAGED_AMOUNT, amount);
    const Lufia2ExecutionResult result = add
        ? Lufia2GoldAddStagedAmount(&memory, &cpu)
        : Lufia2GoldSubtractStagedAmount(&memory, &cpu);
    const uint32_t actual = Read24(&bus, WRAM_GOLD);
    const uint32_t expected_pc = add ? 0x81f59au : 0x81f5bcu;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == expected_pc && actual == expected && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x7eu;
    if (!ok) {
        fprintf(stderr, "FAIL staged %s: got=$%06X expected=$%06X flow=%u pc=$%06X stack=$%04X\n",
                label, actual, expected, (unsigned)result.flow, result.pc,
                cpu.stack);
    }
    free(bus.bytes);
    return ok ? 0 : 1;
}

static int MenuCreditCase(const char *label, uint32_t initial,
                          uint32_t price, uint32_t expected) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    Prepare(&cpu, 0x82u);
    Write24(&bus, WRAM_GOLD, initial);
    Write24(&bus, WRAM_MENU_PURCHASE_PRICE, price);
    const Lufia2ExecutionResult result =
        Lufia2MenuCreditSelectionGold(&memory, &cpu);
    const uint32_t actual = Read24(&bus, WRAM_GOLD);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82983cu && actual == expected && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x82u && cpu.data_bank == 0x7eu;
    if (!ok) {
        fprintf(stderr, "FAIL menu credit %s: got=$%06X expected=$%06X flow=%u pc=$%06X\n",
                label, actual, expected, (unsigned)result.flow, result.pc);
    }
    free(bus.bytes);
    return ok ? 0 : 1;
}

int main(void) {
    int failures = 0;
    failures |= MainCase("add carries from low word", true, 0x00ffffu, 1u,
                         0x010000u, 1u);
    failures |= MainCase("add reaches cap", true, 0x98967eu, 1u,
                         0x98967fu, 0u);
    failures |= MainCase("add clamps above cap", true, 0x98967fu, 1u,
                         0x98967fu, 0u);
    failures |= MainCase("spend borrows from high byte", false, 0x010000u,
                         1u, 0x00ffffu, 1u);
    failures |= MainCase("spend exact balance", false, 100u, 100u, 0u, 0u);
    failures |= MainCase("insufficient spend restores balance", false, 100u,
                         101u, 100u, 0u);
    failures |= StagedCase("add ordinary", true, 0x010203u, 0x000102u,
                           0x010305u);
    failures |= StagedCase("add saturates at 24-bit max", true, 0xffffffu,
                           1u, 0xffffffu);
    failures |= StagedCase("subtract ordinary", false, 0x010203u, 0x000102u,
                           0x010101u);
    failures |= StagedCase("subtract underflow saturates at zero", false,
                           0x000001u, 2u, 0u);
    failures |= MenuCreditCase("shortcut price", 0u, 10000u, 10000u);
    failures |= MenuCreditCase("word carry", 0x00ffffu, 10000u, 0x01270fu);
    failures |= MenuCreditCase("cap", 0x989000u, 10000u, 0x98967fu);
    if (failures) return 1;
    puts("gold arithmetic: 13 source cases passed (main, staged, and selection-credit paths)");
    return 0;
}
