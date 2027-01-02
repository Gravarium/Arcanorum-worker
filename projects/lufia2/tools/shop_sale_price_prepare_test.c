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
    unsigned price_adjust_calls;
    unsigned record_loads;
    unsigned errors;
} State;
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
static uint16_t ReadWram16(const Bus *bus, uint32_t address) {
    return (uint16_t)(ReadWram(bus, address) |
        ((uint16_t)ReadWram(bus, address + 1u) << 8u));
}
static void WriteWram16(Bus *bus, uint32_t address, uint16_t value) {
    WriteWram(bus, address, (uint8_t)value);
    WriteWram(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint8_t PriceChild(void *context, Lufia2CpuState *cpu,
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

static uint8_t CountChild(void *context, Lufia2CpuState *cpu,
                          uint32_t target, uint32_t site, uint8_t frame) {
    State *state = context;
    if (target == 0x81f1c5u && site == 0x82da1bu && frame == 3u) {
        ++state->record_loads;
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
        return PriceChild(context, cpu, target, site, frame);
    ++state->errors;
    return 0u;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame) {
    State *state = context;
    if (target == 0x82da13u && site == 0x82d98bu && frame == 2u) {
        const Lufia2ExecutionResult counted = Lufia2MenuShopCountEquippedItems(
            state->memory, cpu, CountChild, state);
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
    const unsigned slot = 2u;
    const unsigned item_id = 5u;
    WriteWram(&bus, WRAM_MENU_PRICE_ADJUST_MODE, 0u);
    WriteWram(&bus, WRAM_MENU_LIST_SELECTION, (uint8_t)slot);
    WriteWram16(&bus, WRAM_INVENTORY_PACKED_ITEMS + 2u * slot,
                (uint16_t)((3u << 9u) | item_id));
    /* Synthetic bank-$96 item pointer and the direct price bytes in its record. */
    Write(&bus, 0x96cf69u + item_id * 2u, 0x97u);
    Write(&bus, 0x96cf69u + item_id * 2u + 1u, 0u);
    static const char name[] = "TEST ITEM   ";
    for (unsigned i = 0u; i < 12u; ++i)
        Write(&bus, 0x9ec7e8u + item_id * 12u + i, (uint8_t)name[i]);
    Write(&bus, 0x96d005u, (uint8_t)1001u);
    Write(&bus, 0x96d006u, (uint8_t)(1001u >> 8u));
    const Lufia2ExecutionResult result = Lufia2MenuShopPrepareItemSale(
        &memory, &cpu, Child, &state);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82da12u && state.record_loads == 1u &&
        state.price_adjust_calls == 1u && state.errors == 0u &&
        ReadWram16(&bus, WRAM_MENU_SELECTED_SPELL) == item_id &&
        ReadWram(&bus, WRAM_BATTLE_PORTRAIT_POSES + 1u) == 3u &&
        ReadWram(&bus, WRAM_BATTLE_PORTRAIT_POSES) == 1u &&
        ReadWram16(&bus, WRAM_MENU_DISPLAY_PRICE) == 501u &&
        ReadWram16(&bus, WRAM_MENU_PURCHASE_PRICE) == 501u &&
        ReadWram(&bus, WRAM_MENU_PURCHASE_PRICE + 2u) == 0u &&
        ReadWram16(&bus, WRAM_MENU_ITEM_QUANTITY) == 4u &&
        cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr, "FAIL sale price prep: flow=%u pc=$%06X selected=%u limit=%u qty=%u display=%u purchase=%u high=%u loads=%u adjust=%u errors=%u stack=$%04X\n",
                (unsigned)result.flow, result.pc,
                ReadWram16(&bus, WRAM_MENU_SELECTED_SPELL),
                ReadWram(&bus, WRAM_BATTLE_PORTRAIT_POSES + 1u),
                ReadWram(&bus, WRAM_BATTLE_PORTRAIT_POSES),
                ReadWram16(&bus, WRAM_MENU_DISPLAY_PRICE),
                ReadWram16(&bus, WRAM_MENU_PURCHASE_PRICE),
                ReadWram(&bus, WRAM_MENU_PURCHASE_PRICE + 2u),
                state.record_loads, state.price_adjust_calls,
                state.errors, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    puts("sale price preparation: actual slot/item/price-adjust path yields a 501-gold purchase price");
    free(bus.bytes);
    return 0;
}
