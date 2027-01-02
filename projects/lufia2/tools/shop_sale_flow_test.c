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
    uint32_t targets[11];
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
static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0xffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0xffffffu] << 8u));
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0xffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0xffffffu] = (uint8_t)(value >> 8u);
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
        WriteWram((Bus *)state->memory->context, WRAM_BATTLE_PORTRAIT_POSES, 2u);
        Write24Wram((Bus *)state->memory->context, WRAM_MENU_PURCHASE_PRICE, 50u);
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
    /* Item 5's synthetic relative pointer resolves to bank-$96:$D000. */
    Write16(&bus, 0x96cf69u + item_id * 2u, 0x0097u);
    bus.bytes[0x96d000u] = 0u; /* low byte has no protected-sale bit */
    Write24Wram(&bus, WRAM_GOLD, 200u);
    const Lufia2ExecutionResult result = Lufia2MenuShopSellItem(
        &memory, &cpu, Child, &state);
    const unsigned counter_byte = bus.bytes[0x7ff080u + (item_id >> 1u)];
    const unsigned selected_item = Read16(&bus,
        0x7e0000u | (WRAM_INVENTORY_PACKED_ITEMS + selected_slot * 2u));
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82df32u && !cpu.carry && state.count == 11u &&
        state.errors == 0u && Read24Wram(&bus, WRAM_GOLD) == 250u &&
        (counter_byte >> 4u) == 2u && selected_item == 0u &&
        state.targets[0] == 0x81f194u && state.targets[3] == 0x828b08u &&
        state.targets[5] == 0x82fc97u && state.targets[6] == 0x82fad0u &&
        state.targets[7] == 0x829808u && state.targets[10] == 0x82895bu &&
        cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr, "FAIL shop sale flow: flow=%u pc=$%06X carry=%u gold=%u counter=$%02X slot=$%04X calls=%u errors=%u stack=$%04X\n",
                (unsigned)result.flow, result.pc, cpu.carry,
                Read24Wram(&bus, WRAM_GOLD), counter_byte, selected_item,
                state.count, state.errors, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    puts("shop sale flow: actual sale/counter/remove/credit routines preserve order and state");
    free(bus.bytes);
    return 0;
}
