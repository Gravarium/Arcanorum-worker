#include "core/cpu_internal.h"
#include "core/cpu_ops.h"
#include "lufia2/menu.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, DP_SHOP_COUNTS = 4u, DP_SHOP_EQUIPPED_COUNT = 5u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct State {
    const Lufia2Memory *memory;
    unsigned errors;
    unsigned calls;
    uint8_t listed_count;
    uint8_t equipped_count;
    uint16_t message_y;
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
static uint8_t ReadWram(const Bus *bus, uint32_t address) {
    return bus->bytes[0x7e0000u | address];
}
static void WriteWram16(Bus *bus, uint32_t address, uint16_t value) {
    WriteWram(bus, address, (uint8_t)value);
    WriteWram(bus, address + 1u, (uint8_t)(value >> 8u));
}
static uint16_t ReadWram16(const Bus *bus, uint32_t address) {
    return (uint16_t)(ReadWram(bus, address) |
        ((uint16_t)ReadWram(bus, address + 1u) << 8u));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame) {
    State *state = context;
    ++state->calls;
    if (target == 0x82e709u && site == 0x82d7beu && frame == 2u) {
        const Lufia2ExecutionResult selected =
            Lufia2MenuShopSelectItem(state->memory, cpu);
        if (selected.flow != LUFIA2_EXECUTION_RETURNED ||
            selected.pc != 0x82e717u)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82da13u && site == 0x82d7c2u && frame == 2u) {
        /* Isolate stock-limit arithmetic from record/equipment UI services. */
        Write(state->memory->context, DP_SHOP_COUNTS, state->listed_count);
        Write(state->memory->context, DP_SHOP_EQUIPPED_COUNT,
              state->equipped_count);
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82fc7du && site == 0x82d7f6u && frame == 2u) {
        const Lufia2ExecutionResult count =
            Lufia2MenuCountOwnedItem(state->memory, cpu);
        if (count.flow != LUFIA2_EXECUTION_RETURNED || count.pc != 0x82fc96u)
            ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82fb04u && site == 0x82d808u && frame == 2u) {
        OpLoadA(cpu, 0x20u);
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82de53u && site == 0x82d860u && frame == 2u) {
        state->message_y = cpu->y;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if ((target == 0x8283ebu && site == 0x82d814u && frame == 2u) ||
        (target == 0x82810eu &&
         (site == 0x82d81du || site == 0x82d826u) && frame == 2u) ||
        (target == 0x8298c7u && site == 0x82d877u && frame == 2u) ||
        (target == 0x8289c4u && site == 0x82d898u && frame == 2u) ||
        (target == 0x8293f6u && site == 0x82d89du && frame == 2u)) {
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x808878u &&
        (site == 0x82d86au || site == 0x82d881u) && frame == 3u) {
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    ++state->errors;
    return 0u;
}

static int RunStockCase(unsigned stock, unsigned listed_count,
                        unsigned equipped_count, unsigned expected_limit) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    State state = {.memory = &memory, .listed_count = (uint8_t)listed_count,
                   .equipped_count = (uint8_t)equipped_count};
    const unsigned item_id = 5u;
    bus.bytes[0xfcu] = 0xe0u;
    bus.bytes[0xfdu] = 0x97u;
    bus.bytes[0xfeu] = 0x7eu;
    WriteWram(&bus, WRAM_MENU_PRICE_ADJUST_MODE, 3u);
    WriteWram(&bus, WRAM_MENU_LIST_SELECTION, 0u);
    WriteWram16(&bus, 0x97e0u, (uint16_t)((stock << 9u) | item_id));
    WriteWram16(&bus, 0x93e0u, (uint16_t)listed_count);
    WriteWram(&bus, WRAM_MENU_DISPLAY_PRICE, 0xe9u);
    WriteWram(&bus, WRAM_MENU_DISPLAY_PRICE + 1u, 0x03u);
    bus.bytes[0x7ff080u + (item_id >> 1u)] = (uint8_t)(stock << 4u);

    const Lufia2ExecutionResult result = Lufia2MenuShopPrepareItemPurchase(
        &memory, &cpu, Child, &state);
    const unsigned quantity = ReadWram(&bus, WRAM_BATTLE_PORTRAIT_POSES);
    const unsigned quantity_limit = ReadWram(&bus, WRAM_BATTLE_PORTRAIT_POSES + 1u);
    const unsigned stock_limit = ReadWram(&bus, WRAM_MENU_SHOP_STOCK_LIMIT);
    const unsigned expected_quantity = stock == 0u ? 0u : 1u;
    const unsigned expected_message_y = stock == 0u ? 0x10u : 1u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82d8a4u && state.errors == 0u && state.calls == 13u &&
        ReadWram(&bus, WRAM_MENU_SELECTED_SPELL) == item_id &&
        stock_limit == stock && quantity_limit == expected_limit &&
        quantity == expected_quantity && state.message_y == expected_message_y &&
        ReadWram16(&bus, WRAM_MENU_PURCHASE_PRICE) == 1001u &&
        ReadWram(&bus, WRAM_MENU_PURCHASE_PRICE + 2u) == 0u &&
        cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr, "FAIL stock prep: stock=%u list=%u equipped=%u expected_limit=%u flow=%u pc=$%06X selected=%u limit=%u stock_limit=%u quantity=%u y=$%04X price=%u calls=%u errors=%u stack=$%04X\n",
                stock, listed_count, equipped_count, expected_limit,
                (unsigned)result.flow, result.pc,
                ReadWram(&bus, WRAM_MENU_SELECTED_SPELL), quantity_limit,
                stock_limit, quantity, cpu.y,
                ReadWram16(&bus, WRAM_MENU_PURCHASE_PRICE),
                state.calls, state.errors, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    return 0;
}

int main(void) {
    if (RunStockCase(0u, 0u, 0u, 0u) ||
        RunStockCase(1u, 0u, 0u, 1u) ||
        RunStockCase(7u, 0u, 95u, 4u) ||
        RunStockCase(7u, 2u, 96u, 1u))
        return 1;
    puts("shop purchase stock prep: empty-stock gate and stock/equipment caps passed");
    return 0;
}
