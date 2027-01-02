#include "core/cpu_internal.h"
#include "lufia2/item.h"
#include "lufia2/menu.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24 };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct State {
    const Lufia2Memory *memory;
    unsigned parent_count;
    unsigned receive_checks;
    unsigned add_calls;
    unsigned order_errors;
    uint32_t parent_targets[5];
    uint32_t parent_sites[5];
} State;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void WriteWram(Bus *bus, uint32_t address, uint8_t value) {
    bus->bytes[0x7e0000u | address] = value;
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

static uint8_t ReceiveChild(void *context, Lufia2CpuState *cpu,
                            uint32_t target, uint32_t site, uint8_t frame) {
    State *state = context;
    if (target == 0x82fb1fu && site == 0x82e145u && frame == 3u) {
        ++state->receive_checks;
        cpu->carry = 0u;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82faa0u && site == 0x82e14eu && frame == 2u &&
        A8(cpu) == 3u) {
        const Lufia2ExecutionResult added =
            Lufia2InventoryIncreaseSlotQuantity(state->memory, cpu);
        if (added.flow != LUFIA2_EXECUTION_RETURNED ||
            added.pc != 0x82facfu)
            ++state->order_errors;
        ++state->add_calls;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    ++state->order_errors;
    return 0u;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame) {
    State *state = context;
    if (state->parent_count < 5u) {
        state->parent_targets[state->parent_count] = target;
        state->parent_sites[state->parent_count] = site;
    }
    ++state->parent_count;
    if (target == 0x829855u && site == 0x82e033u && frame == 2u) {
        const Lufia2ExecutionResult check =
            Lufia2MenuCheckSelectionGold(state->memory, cpu);
        if (check.pc != 0x829866u) ++state->order_errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82895bu && site == 0x82e089u && frame == 2u) {
        SimulateRtsFrame(state->memory, cpu);
        cpu->x = 2u;
        return 1u;
    }
    if (target == 0x82e140u && site == 0x82e08cu && frame == 2u) {
        const Lufia2ExecutionResult receive = Lufia2MenuShopReceiveItem(
            state->memory, cpu, ReceiveChild, state);
        if (receive.flow != LUFIA2_EXECUTION_RETURNED ||
            receive.pc != 0x82e166u)
            ++state->order_errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82e290u && site == 0x82e092u && frame == 2u) {
        const Lufia2ExecutionResult spend =
            Lufia2MenuSpendSelectionGold(state->memory, cpu);
        if (spend.flow != LUFIA2_EXECUTION_RETURNED ||
            spend.pc != 0x829854u)
            ++state->order_errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82de75u && site == 0x82e095u && frame == 2u) {
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    ++state->order_errors;
    return 0u;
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
    State state = {.memory = &memory};
    Write24(&bus, WRAM_GOLD, 500u);
    Write24(&bus, WRAM_MENU_PURCHASE_PRICE, 120u);
    WriteWram(&bus, WRAM_BATTLE_CAPSULE_SLOT_FLAG, 0u);
    WriteWram(&bus, WRAM_MENU_ITEM_QUANTITY, 0x20u);
    WriteWram(&bus, WRAM_MENU_SELECTED_SPELL, 0x34u);
    WriteWram(&bus, WRAM_BATTLE_PORTRAIT_POSES, 3u);
    bus.bytes[0x7e0000u | (WRAM_INVENTORY_PACKED_ITEMS + 2u)] = 0x34u;
    bus.bytes[0x7e0000u | (WRAM_INVENTORY_PACKED_ITEMS + 3u)] = 0x04u;
    const Lufia2ExecutionResult result = Lufia2MenuShopBuyItem(
        &memory, &cpu, Child, &state);
    const uint32_t gold = Read24(&bus, WRAM_GOLD);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82e099u && !cpu.carry && gold == 380u &&
        state.parent_count == 5u && state.receive_checks == 1u &&
        state.add_calls == 1u && state.order_errors == 0u &&
        state.parent_targets[0] == 0x829855u &&
        state.parent_targets[1] == 0x82895bu &&
        state.parent_targets[2] == 0x82e140u &&
        state.parent_targets[3] == 0x82e290u &&
        state.parent_targets[4] == 0x82de75u &&
        state.parent_sites[2] == 0x82e08cu &&
        state.parent_sites[3] == 0x82e092u && cpu.stack == 0x1ff0u &&
        (bus.bytes[0x7e0000u | (WRAM_INVENTORY_PACKED_ITEMS + 2u)] |
         ((uint16_t)bus.bytes[0x7e0000u | (WRAM_INVENTORY_PACKED_ITEMS + 3u)] << 8u)) ==
            (uint16_t)((5u << 9u) | 0x34u);
    if (!ok) {
        fprintf(stderr, "FAIL shop purchase flow: flow=%u pc=$%06X carry=%u gold=%u calls=%u receive=%u add=%u errors=%u stack=$%04X\n",
                (unsigned)result.flow, result.pc, cpu.carry, gold,
                state.parent_count, state.receive_checks, state.add_calls,
                state.order_errors, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    puts("shop purchase flow: actual buy/check/receive/inventory-add/payment routines preserve order, add quantity, and debit price");
    free(bus.bytes);
    return 0;
}
