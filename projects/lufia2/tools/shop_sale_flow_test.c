#include "core/cpu_internal.h"
#include "core/cpu_ops.h"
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
    unsigned count;
    unsigned errors;
    unsigned item_record_loads;
    unsigned price_adjust_calls;
    uint32_t targets[11];
} State;
typedef struct PurchaseState {
    const Lufia2Memory *memory;
    unsigned errors;
    unsigned calls;
} PurchaseState;
static uint32_t BusAddress(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16u);
    const uint16_t offset = (uint16_t)address;
    if ((bank == 0x7eu || (bank >= 0x80u && bank <= 0xbfu)) &&
        offset < 0x2000u)
        return offset;
    return address;
}
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[BusAddress(address)];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[BusAddress(address)] = value;
}
static void WriteWram(Bus *bus, uint32_t address, uint8_t value) {
    bus->bytes[BusAddress(0x7e0000u | address)] = value;
}
static uint8_t ReadWram(const Bus *bus, uint32_t address) {
    return bus->bytes[BusAddress(0x7e0000u | address)];
}
static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[BusAddress(address)] |
        ((uint16_t)bus->bytes[BusAddress(address + 1u)] << 8u));
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[BusAddress(address)] = (uint8_t)value;
    bus->bytes[BusAddress(address + 1u)] = (uint8_t)(value >> 8u);
}
static uint32_t Read24Wram(const Bus *bus, uint32_t address) {
    return (uint32_t)ReadWram(bus, address) |
        ((uint32_t)ReadWram(bus, address + 1u) << 8u) |
        ((uint32_t)ReadWram(bus, address + 2u) << 16u);
}
static void Write24Wram(Bus *bus, uint32_t address, uint32_t value) {
    for (unsigned i = 0u; i < 3u; ++i)
        WriteWram(bus, address + i, (uint8_t)(value >> (8u * i)));
}

static uint8_t SalePriceChild(void *context, Lufia2CpuState *cpu,
                              uint32_t target, uint32_t site, uint8_t frame) {
    State *state = context;
    if (target != 0x829918u || site != 0x82da22u || frame != 2u) {
        ++state->errors;
        return 0u;
    }
    ++state->price_adjust_calls;
    const Lufia2ExecutionResult adjusted =
        Lufia2AdjustPurchasePrice(state->memory, cpu);
    if (adjusted.flow != LUFIA2_EXECUTION_RETURNED ||
        adjusted.pc != 0x82994du)
        ++state->errors;
    SimulateRtsFrame(state->memory, cpu);
    return 1u;
}

static uint8_t SaleRecordChild(void *context, Lufia2CpuState *cpu,
                               uint32_t target, uint32_t site, uint8_t frame) {
    State *state = context;
    if (target == 0x81f1c5u && site == 0x82da1bu && frame == 3u) {
        ++state->item_record_loads;
        const uint8_t return_bank = cpu->program_bank;
        cpu->program_bank = 0x81u;
        const Lufia2ExecutionResult loaded =
            Lufia2LoadItemRecord(state->memory, cpu);
        cpu->program_bank = return_bank;
        if (loaded.flow != LUFIA2_EXECUTION_RETURNED ||
            loaded.pc != 0x81f290u)
            ++state->errors;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x829918u && site == 0x82da22u && frame == 2u)
        return SalePriceChild(context, cpu, target, site, frame);
    ++state->errors;
    return 0u;
}

static uint8_t SalePrepareChild(void *context, Lufia2CpuState *cpu,
                                uint32_t target, uint32_t site, uint8_t frame) {
    State *state = context;
    if (target == 0x82da13u && site == 0x82d98bu && frame == 2u) {
        const Lufia2ExecutionResult counted = Lufia2MenuShopCountEquippedItems(
            state->memory, cpu, SaleRecordChild, state);
        if (counted.flow != LUFIA2_EXECUTION_RETURNED ||
            counted.pc != 0x82da5bu)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82fb04u && site == 0x82d9a6u && frame == 2u) {
        OpLoadA(cpu, 4u);
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if ((target == 0x8283ebu && site == 0x82d9b2u && frame == 2u) ||
        (target == 0x82810eu && (site == 0x82d9bbu || site == 0x82d9c4u) && frame == 2u) ||
        (target == 0x82de53u && site == 0x82d9ccu && frame == 2u) ||
        (target == 0x8289c4u && site == 0x82da06u && frame == 2u) ||
        (target == 0x8293f6u && site == 0x82da0bu && frame == 2u)) {
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x808878u &&
        (site == 0x82d9dbu || site == 0x82d9efu) && frame == 3u) {
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    ++state->errors;
    return 0u;
}

static uint8_t PurchaseFinishChild(void *context, Lufia2CpuState *cpu,
                                   uint32_t target, uint32_t site, uint8_t frame) {
    PurchaseState *state = context;
    if (target == 0x82fcc7u && site == 0x82de84u && frame == 2u) {
        const Lufia2ExecutionResult changed =
            Lufia2ItemDecrementPackedCount(state->memory, cpu);
        if (changed.flow != LUFIA2_EXECUTION_RETURNED ||
            changed.pc != 0x82fcecu)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x80953bu &&
        ((site == 0x82de8bu || site == 0x82de91u) && frame == 3u)) {
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82895bu && site == 0x82de9au && frame == 2u) {
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82de53u && site == 0x82dea0u && frame == 2u) {
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    ++state->errors;
    return 0u;
}

static uint8_t PurchaseReceiveChild(void *context, Lufia2CpuState *cpu,
                                    uint32_t target, uint32_t site, uint8_t frame) {
    PurchaseState *state = context;
    if (target == 0x82fb1fu && site == 0x82e145u && frame == 3u) {
        const Lufia2ExecutionResult count =
            Lufia2ItemPossessionCount(state->memory, cpu);
        if (count.flow != LUFIA2_EXECUTION_RETURNED ||
            count.pc != 0x82fb47u || !cpu->carry)
            ++state->errors;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82fb94u && site == 0x82e153u && frame == 2u) {
        const Lufia2ExecutionResult found =
            Lufia2InventoryFindEmptySlot(state->memory, cpu);
        if (found.flow != LUFIA2_EXECUTION_RETURNED ||
            found.pc != 0x82fba6u || cpu->carry)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82f9e8u && site == 0x82e161u && frame == 2u) {
        const Lufia2ExecutionResult stored =
            Lufia2InventoryStorePackedSlot(state->memory, cpu);
        if (stored.flow != LUFIA2_EXECUTION_RETURNED ||
            stored.pc != 0x82f9f1u)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    ++state->errors;
    return 0u;
}

static uint8_t PurchaseChild(void *context, Lufia2CpuState *cpu,
                             uint32_t target, uint32_t site, uint8_t frame) {
    PurchaseState *state = context;
    ++state->calls;
    if (target == 0x829855u && site == 0x82e033u && frame == 2u) {
        const Lufia2ExecutionResult check =
            Lufia2MenuCheckSelectionGold(state->memory, cpu);
        if (check.flow != LUFIA2_EXECUTION_RETURNED || check.pc != 0x829866u)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82895bu && site == 0x82e089u && frame == 2u) {
        SimulateRtsFrame(state->memory, cpu);
        cpu->x = 2u;
        return 1u;
    }
    if (target == 0x82e140u && site == 0x82e08cu && frame == 2u) {
        const Lufia2ExecutionResult received = Lufia2MenuShopReceiveItem(
            state->memory, cpu, PurchaseReceiveChild, state);
        if (received.flow != LUFIA2_EXECUTION_RETURNED ||
            received.pc != 0x82e166u)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82e290u && site == 0x82e092u && frame == 2u) {
        const Lufia2ExecutionResult spent =
            Lufia2MenuSpendSelectionGold(state->memory, cpu);
        if (spent.flow != LUFIA2_EXECUTION_RETURNED ||
            spent.pc != 0x829854u)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82de75u && site == 0x82e095u && frame == 2u) {
        const Lufia2ExecutionResult finished = Lufia2MenuShopFinishTransaction(
            state->memory, cpu, PurchaseFinishChild, state);
        if (finished.flow != LUFIA2_EXECUTION_RETURNED ||
            finished.pc != 0x82dea3u)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    ++state->errors;
    return 0u;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame) {
    State *state = context;
    if (state->count < 11u) state->targets[state->count] = target;
    ++state->count;
    if (target == 0x81f194u && site == 0x82deb5u && frame == 3u) {
        const uint8_t return_bank = cpu->program_bank;
        cpu->program_bank = 0x81u;
        const Lufia2ExecutionResult record =
            Lufia2ItemRecordByte(state->memory, cpu);
        cpu->program_bank = return_bank;
        if (record.pc != 0x81f1aau) ++state->errors;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x80953bu && (site == 0x82dec6u || site == 0x82def1u) && frame == 3u) {
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82d970u && site == 0x82decau && frame == 2u) {
        const Lufia2ExecutionResult prepared = Lufia2MenuShopPrepareItemSale(
            state->memory, cpu, SalePrepareChild, state);
        if (prepared.flow != LUFIA2_EXECUTION_RETURNED ||
            prepared.pc != 0x82da12u)
            ++state->errors;
        /* Model the confirmed two-unit quantity after the real UI-prep path. */
        WriteWram((Bus *)state->memory->context, WRAM_BATTLE_PORTRAIT_POSES, 2u);
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x828b08u && site == 0x82decfu && frame == 2u) {
        OpLoadA(cpu, 2u);
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82fc97u && site == 0x82df02u && frame == 2u) {
        const Lufia2ExecutionResult changed =
            Lufia2ItemIncrementPackedCount(state->memory, cpu);
        if (changed.pc != 0x82fcc6u) ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82fad0u && site == 0x82df0du && frame == 2u) {
        const Lufia2ExecutionResult removed =
            Lufia2ItemSubtractSlotQuantity(state->memory, cpu);
        if (removed.pc != 0x82faf3u) ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x829808u && site == 0x82df12u && frame == 2u) {
        const Lufia2ExecutionResult credited =
            Lufia2MenuCreditSelectionGold(state->memory, cpu);
        if (credited.pc != 0x82983cu) ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82e433u && site == 0x82df15u && frame == 2u) {
        const Lufia2ExecutionResult rebuilt =
            Lufia2MenuBuildOwnedItemList(state->memory, cpu);
        if (rebuilt.flow != LUFIA2_EXECUTION_RETURNED ||
            rebuilt.pc != 0x82e46au)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82de75u && site == 0x82df18u && frame == 2u) {
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82895bu && site == 0x82df23u && frame == 2u) {
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    ++state->errors;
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
    const unsigned selected_slot = 1u;
    const unsigned item_id = 5u;
    WriteWram(&bus, WRAM_MENU_LIST_SELECTION, (uint8_t)selected_slot);
    Write16(&bus, 0x7e0000u | (WRAM_INVENTORY_PACKED_ITEMS + selected_slot * 2u),
            (uint16_t)((2u << 9u) | item_id));
    /* Synthetic bank-$96 record feeds permission and actual sale-price prep. */
    Write16(&bus, 0x96cf69u + item_id * 2u, 0x0097u);
    bus.bytes[0x96d000u] = 0u; /* no protected-sale bit */
    bus.bytes[0x96d005u] = (uint8_t)1001u;
    bus.bytes[0x96d006u] = (uint8_t)(1001u >> 8u);
    static const char name[] = "TEST ITEM   ";
    for (unsigned i = 0u; i < 12u; ++i)
        bus.bytes[0x9ec7e8u + item_id * 12u + i] = (uint8_t)name[i];
    Write24Wram(&bus, WRAM_GOLD, 200u);
    const Lufia2ExecutionResult result = Lufia2MenuShopSellItem(
        &memory, &cpu, Child, &state);
    PurchaseState purchase = {.memory = &memory};
    WriteWram(&bus, WRAM_MENU_PRICE_ADJUST_MODE, 3u);
    WriteWram(&bus, WRAM_MENU_SELECTED_SPELL, (uint8_t)item_id);
    WriteWram(&bus, WRAM_MENU_ITEM_QUANTITY, 0x20u);
    WriteWram(&bus, WRAM_BATTLE_PORTRAIT_POSES, 1u);
    bus.bytes[0x97fda0u] = 0xffu;
    bus.bytes[0x97fda1u] = 0xffu;
    const Lufia2ExecutionResult purchased = Lufia2MenuShopBuyItem(
        &memory, &cpu, PurchaseChild, &purchase);
    const Lufia2ExecutionResult final_list =
        Lufia2MenuBuildOwnedItemList(&memory, &cpu);
    const unsigned counter_byte = bus.bytes[0x7ff080u + (item_id >> 1u)];
    const unsigned selected_item = Read16(&bus,
        0x7e0000u | (WRAM_INVENTORY_PACKED_ITEMS + selected_slot * 2u));
    const unsigned shop_count = Read16(&bus, 0x7e93d0u);
    const unsigned shop_item = Read16(&bus, 0x7e97e0u);
    const unsigned shop_sentinel = Read16(&bus, 0x7e97e2u);
    const unsigned repurchased_slot = Read16(&bus,
        0x7e0000u | WRAM_INVENTORY_PACKED_ITEMS);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82df32u && !cpu.carry && state.count == 11u &&
        state.errors == 0u && state.item_record_loads == 1u &&
        state.price_adjust_calls == 1u &&
        purchased.flow == LUFIA2_EXECUTION_RETURNED &&
        purchased.pc == 0x82e099u && !cpu.carry && purchase.errors == 0u &&
        purchase.calls == 5u && final_list.flow == LUFIA2_EXECUTION_RETURNED &&
        final_list.pc == 0x82e46au && Read24Wram(&bus, WRAM_GOLD) == 200u &&
        (counter_byte >> 4u) == 1u && selected_item == 0u &&
        repurchased_slot == ((1u << 9u) | item_id) &&
        shop_count == 1u && shop_item == ((1u << 9u) | item_id) &&
        shop_sentinel == 0u &&
        state.targets[0] == 0x81f194u && state.targets[3] == 0x828b08u &&
        state.targets[5] == 0x82fc97u && state.targets[6] == 0x82fad0u &&
        state.targets[7] == 0x829808u && state.targets[10] == 0x82895bu &&
        cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr, "FAIL shop stock roundtrip: sale=%u/$%06X buy=%u/$%06X carry=%u gold=%u counter=$%02X sold_slot=$%04X bought_slot=$%04X shop_count=%u shop_item=$%04X sentinel=$%04X sale_calls=%u buy_calls=%u errors=%u stack=$%04X\n",
                (unsigned)result.flow, result.pc,
                (unsigned)purchased.flow, purchased.pc, cpu.carry,
                Read24Wram(&bus, WRAM_GOLD), counter_byte, selected_item,
                repurchased_slot, shop_count, shop_item, shop_sentinel,
                state.count, purchase.calls, state.errors + purchase.errors,
                cpu.stack);
        free(bus.bytes);
        return 1;
    }
    puts("shop stock roundtrip: actual record/sale/list/buy/stock-decrement paths pass");
    free(bus.bytes);
    return 0;
}
