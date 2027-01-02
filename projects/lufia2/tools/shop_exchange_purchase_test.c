#include "core/cpu_internal.h"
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
    uint32_t targets[6];
} State;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint8_t ReadWram(const Bus *bus, uint32_t address) {
    return bus->bytes[0x7e0000u | address];
}
static void WriteWram(Bus *bus, uint32_t address, uint8_t value) {
    bus->bytes[0x7e0000u | address] = value;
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
    if (state->count < 6u) state->targets[state->count] = target;
    ++state->count;
    if (target == 0x829855u && site == 0x82e0a9u && frame == 2u) {
        const Lufia2ExecutionResult check =
            Lufia2MenuCheckSelectionGold(state->memory, cpu);
        if (check.pc != 0x829866u) ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82e0e2u && site == 0x82e0b9u && frame == 2u) {
        const Lufia2ExecutionResult value =
            Lufia2MenuShopExchangeUnitValue(state->memory, cpu);
        if (value.pc != 0x82e0efu) ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x828000u && site == 0x82e0bfu && frame == 3u) {
        const uint16_t a = Read16((const Bus *)state->memory->context,
                                  0x7e0000u | WRAM_SYSTEM_MULTIPLY_A);
        const uint16_t b = Read16((const Bus *)state->memory->context,
                                  0x7e0000u | WRAM_SYSTEM_MULTIPLY_B);
        Write24Wram((Bus *)state->memory->context, WRAM_SYSTEM_MULTIPLY_PRODUCT,
                    (uint32_t)a * b);
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82983du && site == 0x82e0d1u && frame == 2u) {
        const Lufia2ExecutionResult spent =
            Lufia2MenuSpendSelectionGold(state->memory, cpu);
        if (spent.pc != 0x829854u) ++state->errors;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x829867u && site == 0x82e0d4u && frame == 3u) {
        const Lufia2ExecutionResult credited =
            Lufia2MenuCreditExchangeBalance(state->memory, cpu);
        if (credited.pc != 0x82989cu) ++state->errors;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x82de75u && site == 0x82e0d8u && frame == 2u) {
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
    Write24Wram(&bus, WRAM_GOLD, 500u);
    Write24Wram(&bus, WRAM_MENU_PURCHASE_PRICE, 120u);
    Write24Wram(&bus, WRAM_MENU_EXCHANGE_BALANCE, 100u);
    WriteWram(&bus, WRAM_BATTLE_PORTRAIT_POSES, 3u);
    Write16(&bus, 0x7e0000u | WRAM_MENU_SELECTED_SPELL, 0x018au);
    Write16(&bus, 0x82e0f0u, 7u);
    const Lufia2ExecutionResult result = Lufia2MenuShopBuyExchangeUnits(
        &memory, &cpu, Child, &state);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82e0dcu && !cpu.carry &&
        Read24Wram(&bus, WRAM_GOLD) == 380u &&
        Read24Wram(&bus, WRAM_MENU_EXCHANGE_BALANCE) == 121u &&
        Read24Wram(&bus, WRAM_MENU_EXCHANGE_PRICE) == 21u &&
        state.count == 6u && state.errors == 0u &&
        state.targets[0] == 0x829855u && state.targets[1] == 0x82e0e2u &&
        state.targets[2] == 0x828000u && state.targets[3] == 0x82983du &&
        state.targets[4] == 0x829867u && state.targets[5] == 0x82de75u &&
        cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr, "FAIL exchange purchase: flow=%u pc=$%06X carry=%u gold=%u exchange=%u price=%u calls=%u errors=%u stack=$%04X\n",
                (unsigned)result.flow, result.pc, cpu.carry,
                Read24Wram(&bus, WRAM_GOLD),
                Read24Wram(&bus, WRAM_MENU_EXCHANGE_BALANCE),
                Read24Wram(&bus, WRAM_MENU_EXCHANGE_PRICE), state.count,
                state.errors, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    puts("exchange purchase: actual routine checks gold, computes units, debits price, and credits exchange balance");
    free(bus.bytes);
    return 0;
}
