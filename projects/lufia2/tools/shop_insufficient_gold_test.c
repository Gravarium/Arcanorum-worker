#include "core/cpu_internal.h"
#include "lufia2/menu.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24 };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned checks;
    uint32_t unexpected;
} ChildState;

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

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    if (target != 0x829855u || site != 0x82e033u || frame_size != 2u) {
        state->unexpected = target;
        return 0u;
    }
    ++state->checks;
    const Lufia2ExecutionResult checked = Lufia2MenuCheckSelectionGold(
        state->memory, cpu);
    if (checked.flow != LUFIA2_EXECUTION_RETURNED || checked.pc != 0x829866u)
        return 0u;
    SimulateRtsFrame(state->memory, cpu);
    return 1u;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState state = {.memory = &memory};
    const uint32_t initial_gold = 500u;
    Write24(&bus, WRAM_GOLD, initial_gold);
    Write24(&bus, WRAM_MENU_PURCHASE_PRICE, 501u);
    Write(&bus, WRAM_BATTLE_CAPSULE_SLOT_FLAG, 0u);
    const Lufia2ExecutionResult result = Lufia2MenuShopBuyItem(
        &memory, &cpu, Child, &state);
    const uint32_t actual_gold = Read24(&bus, WRAM_GOLD);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82e0a8u && cpu.carry && cpu.y == 0x8006u &&
        actual_gold == initial_gold && state.checks == 1u &&
        state.unexpected == 0u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x82u && cpu.data_bank == 0x7eu;
    if (!ok) {
        fprintf(stderr, "FAIL insufficient shop gold: flow=%u pc=$%06X carry=%u Y=$%04X gold=%u/%u checks=%u unexpected=$%06X stack=$%04X\n",
                (unsigned)result.flow, result.pc, cpu.carry, cpu.y,
                actual_gold, initial_gold, state.checks, state.unexpected,
                cpu.stack);
        free(bus.bytes);
        return 1;
    }
    cpu = (Lufia2CpuState){0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    state = (ChildState){.memory = &memory};
    Write24(&bus, WRAM_GOLD, initial_gold);
    Write24(&bus, WRAM_MENU_PURCHASE_PRICE, 100u);
    Write(&bus, 0x7e0000u | WRAM_MENU_ITEM_QUANTITY, 0x60u);
    Write(&bus, 0x7e0000u | (WRAM_BATTLE_PORTRAIT_POSES + 2u), 0u);
    const Lufia2ExecutionResult full_inventory = Lufia2MenuShopBuyItem(
        &memory, &cpu, Child, &state);
    const uint32_t full_actual_gold = Read24(&bus, WRAM_GOLD);
    const int full_ok = full_inventory.flow == LUFIA2_EXECUTION_RETURNED &&
        full_inventory.pc == 0x82e0a8u && cpu.carry && cpu.y == 0x8007u &&
        full_actual_gold == initial_gold && state.checks == 1u &&
        state.unexpected == 0u && cpu.stack == 0x1ff0u;
    if (!full_ok) {
        fprintf(stderr, "FAIL full shop inventory: flow=%u pc=$%06X carry=%u Y=$%04X gold=%u/%u checks=%u unexpected=$%06X stack=$%04X\n",
                (unsigned)full_inventory.flow, full_inventory.pc, cpu.carry,
                cpu.y, full_actual_gold, initial_gold, state.checks,
                state.unexpected, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    puts("shop buy rejection: insufficient gold and 96-slot-capacity checks preserve balance and return status");
    free(bus.bytes);
    return 0;
}
