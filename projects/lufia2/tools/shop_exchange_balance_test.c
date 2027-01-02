#include "core/cpu_internal.h"
#include "lufia2/menu.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, EXCHANGE_CAP = 0x98967fu };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint32_t Read24(const Bus *bus, uint32_t address) {
    return (uint32_t)bus->bytes[0x7e0000u | address] |
        ((uint32_t)bus->bytes[0x7e0000u | (address + 1u)] << 8u) |
        ((uint32_t)bus->bytes[0x7e0000u | (address + 2u)] << 16u);
}
static void Write24(Bus *bus, uint32_t address, uint32_t value) {
    for (unsigned i = 0u; i < 3u; ++i)
        bus->bytes[0x7e0000u | (address + i)] = (uint8_t)(value >> (8u * i));
}
static Lufia2CpuState Cpu(void) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    return cpu;
}

static int CheckCredit(const Lufia2Memory *memory, Bus *bus,
                       uint32_t balance, uint32_t price, uint32_t expected) {
    Lufia2CpuState cpu = Cpu();
    Write24(bus, WRAM_MENU_EXCHANGE_BALANCE, balance);
    Write24(bus, WRAM_MENU_EXCHANGE_PRICE, price);
    const Lufia2ExecutionResult result =
        Lufia2MenuCreditExchangeBalance(memory, &cpu);
    return result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82989cu && Read24(bus, WRAM_MENU_EXCHANGE_BALANCE) == expected &&
        cpu.stack == 0x1ff0u;
}
static int CheckDebit(const Lufia2Memory *memory, Bus *bus,
                      uint32_t balance, uint32_t price, int sufficient,
                      uint32_t final_balance) {
    Lufia2CpuState cpu = Cpu();
    Write24(bus, WRAM_MENU_EXCHANGE_BALANCE, balance);
    Write24(bus, WRAM_MENU_EXCHANGE_PRICE, price);
    const Lufia2ExecutionResult checked =
        Lufia2MenuCheckExchangeBalance(memory, &cpu);
    if (checked.flow != LUFIA2_EXECUTION_RETURNED ||
        checked.pc != 0x8298c6u || (cpu.carry != 0u) != (sufficient != 0) ||
        Read24(bus, WRAM_MENU_EXCHANGE_BALANCE) != balance)
        return 0;
    if (sufficient) {
        const Lufia2ExecutionResult spent =
            Lufia2MenuSpendExchangeBalance(memory, &cpu);
        if (spent.flow != LUFIA2_EXECUTION_RETURNED ||
            spent.pc != 0x8298b4u)
            return 0;
    }
    return Read24(bus, WRAM_MENU_EXCHANGE_BALANCE) == final_balance &&
        cpu.stack == 0x1ff0u;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int ok =
        CheckCredit(&memory, &bus, 100u, 20u, 120u) &&
        CheckCredit(&memory, &bus, 0x00ffffu, 1u, 0x010000u) &&
        CheckCredit(&memory, &bus, EXCHANGE_CAP - 5u, 20u, EXCHANGE_CAP) &&
        CheckCredit(&memory, &bus, 0xffffffu, 1u, 0u) &&
        CheckDebit(&memory, &bus, 500u, 499u, 1, 1u) &&
        CheckDebit(&memory, &bus, 500u, 500u, 1, 0u) &&
        CheckDebit(&memory, &bus, 0x010000u, 1u, 1, 0x00ffffu) &&
        CheckDebit(&memory, &bus, 500u, 501u, 0, 500u);
    if (!ok) {
        fprintf(stderr, "FAIL exchange balance credit/check/spend cases\n");
        free(bus.bytes);
        return 1;
    }
    puts("exchange balance: 8 credit/check/spend cases passed (cap, 24-bit carry/wrap/borrow, exact and insufficient)");
    free(bus.bytes);
    return 0;
}
