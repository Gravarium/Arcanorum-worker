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
    unsigned store_calls;
    uint8_t item_missing;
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
static void WriteWram16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[0x7e0000u | address] = (uint8_t)value;
    bus->bytes[0x7e0000u | (address + 1u)] = (uint8_t)(value >> 8u);
}
static uint16_t ReadWram16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[0x7e0000u | address] |
        ((uint16_t)bus->bytes[0x7e0000u | (address + 1u)] << 8u));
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
        const Lufia2ExecutionResult count =
            Lufia2ItemPossessionCount(state->memory, cpu);
        if (count.flow != LUFIA2_EXECUTION_RETURNED ||
            count.pc != (state->item_missing ? 0x82fb47u : 0x82fb50u) ||
            (cpu->carry != 0u) != (state->item_missing != 0u))
            ++state->order_errors;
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
    if (target == 0x82fb94u && site == 0x82e153u && frame == 2u &&
        state->item_missing) {
        const Lufia2ExecutionResult found =
            Lufia2InventoryFindEmptySlot(state->memory, cpu);
        if (found.flow != LUFIA2_EXECUTION_RETURNED ||
            found.pc != 0x82fba6u || cpu->carry)
            ++state->order_errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82f9e8u && site == 0x82e161u && frame == 2u &&
        state->item_missing) {
        const Lufia2ExecutionResult stored =
            Lufia2InventoryStorePackedSlot(state->memory, cpu);
        if (stored.flow != LUFIA2_EXECUTION_RETURNED ||
            stored.pc != 0x82f9f1u)
            ++state->order_errors;
        ++state->store_calls;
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

static int RunPurchaseCase(uint8_t item_missing) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    State state = {.memory = &memory, .item_missing = item_missing};
    Write24(&bus, WRAM_GOLD, 500u);
    Write24(&bus, WRAM_MENU_PURCHASE_PRICE, 120u);
    WriteWram(&bus, WRAM_BATTLE_CAPSULE_SLOT_FLAG, 0u);
    WriteWram(&bus, WRAM_MENU_ITEM_QUANTITY, 0x20u);
    WriteWram(&bus, WRAM_MENU_SELECTED_SPELL, 0x34u);
    WriteWram(&bus, WRAM_BATTLE_PORTRAIT_POSES, 3u);
    bus.bytes[0x97fda0u] = 0xffu;
    bus.bytes[0x97fda1u] = 0xffu;
    if (!item_missing)
        WriteWram16(&bus, WRAM_INVENTORY_PACKED_ITEMS + 2u,
                    (uint16_t)((2u << 9u) | 0x34u));
    const Lufia2ExecutionResult result = Lufia2MenuShopBuyItem(
        &memory, &cpu, Child, &state);
    const uint16_t expected_slot = item_missing ?
        (uint16_t)((3u << 9u) | 0x34u) :
        (uint16_t)((5u << 9u) | 0x34u);
    const uint16_t slot_offset = item_missing ? 0u : 2u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82e099u && !cpu.carry && Read24(&bus, WRAM_GOLD) == 380u &&
        state.parent_count == 5u && state.receive_checks == 1u &&
        state.add_calls == (item_missing ? 0u : 1u) &&
        state.store_calls == (item_missing ? 1u : 0u) &&
        state.order_errors == 0u &&
        state.parent_targets[0] == 0x829855u &&
        state.parent_targets[1] == 0x82895bu &&
        state.parent_targets[2] == 0x82e140u &&
        state.parent_targets[3] == 0x82e290u &&
        state.parent_targets[4] == 0x82de75u &&
        state.parent_sites[2] == 0x82e08cu &&
        state.parent_sites[3] == 0x82e092u && cpu.stack == 0x1ff0u &&
        ReadWram16(&bus, WRAM_INVENTORY_PACKED_ITEMS + slot_offset) == expected_slot;
    if (!ok) {
        fprintf(stderr, "FAIL shop purchase flow missing=%u: flow=%u pc=$%06X carry=%u gold=%u calls=%u receive=%u add=%u store=%u errors=%u slot=$%04X stack=$%04X\n",
                item_missing, (unsigned)result.flow, result.pc, cpu.carry,
                Read24(&bus, WRAM_GOLD), state.parent_count,
                state.receive_checks, state.add_calls, state.store_calls,
                state.order_errors,
                ReadWram16(&bus, WRAM_INVENTORY_PACKED_ITEMS + slot_offset),
                cpu.stack);
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    return 0;
}

int main(void) {
    if (RunPurchaseCase(0u) || RunPurchaseCase(1u)) return 1;
    puts("shop purchase flow: actual buy/check/item-count/receive/inventory-add/payment routines pass existing-stack and empty-slot cases");
    return 0;
}
