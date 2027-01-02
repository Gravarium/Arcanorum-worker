#include "core/cpu_internal.h"
#include "lufia2/menu.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24 };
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

static int CheckCase(const Lufia2Memory *memory, Bus *bus,
                     uint32_t balance, uint32_t price, uint32_t expected,
                     int should_pay) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    Write24(bus, WRAM_GOLD, balance);
    Write24(bus, WRAM_MENU_PURCHASE_PRICE, price);
    const Lufia2ExecutionResult checked =
        Lufia2MenuCheckSelectionGold(memory, &cpu);
    if (checked.flow != LUFIA2_EXECUTION_RETURNED ||
        checked.pc != 0x829866u || (cpu.carry != 0u) != (should_pay != 0) ||
        Read24(bus, WRAM_GOLD) != balance || cpu.stack != 0x1ff0u)
        return 0;
    if (should_pay) {
        const Lufia2ExecutionResult spent =
            Lufia2MenuSpendSelectionGold(memory, &cpu);
        if (spent.flow != LUFIA2_EXECUTION_RETURNED ||
            spent.pc != 0x829854u || Read24(bus, WRAM_GOLD) != expected ||
            cpu.stack != 0x1ff0u)
            return 0;
    } else if (Read24(bus, WRAM_GOLD) != expected) {
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int ok =
        CheckCase(&memory, &bus, 500u, 499u, 1u, 1) &&
        CheckCase(&memory, &bus, 500u, 500u, 0u, 1) &&
        CheckCase(&memory, &bus, 0x010000u, 1u, 0x00ffffu, 1) &&
        CheckCase(&memory, &bus, 500u, 501u, 500u, 0);
    if (!ok) {
        fprintf(stderr, "FAIL shop payment check/spend composition\n");
        free(bus.bytes);
        return 1;
    }
    puts("shop payment check/spend: affordable, exact, 24-bit borrow, and rejected price cases passed");
    free(bus.bytes);
    return 0;
}
