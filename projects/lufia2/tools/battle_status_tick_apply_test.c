#include "core/cpu_internal.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    ACTOR = 0x7e1000u,
    ACTOR_HP = ACTOR + 0x11u,
    ACTOR_STATUS = ACTOR + 0x0fu,
    ACTOR_TICK_COUNT = ACTOR + 0xbau,
    ACTOR_IP = ACTOR + 0xbcu,
    EFFECT_TABLE = 0x859ed6u,
    PARTY_EFFECT_ROW = 0xf60cu,
    ENEMY_EFFECT_ROW = 0xf6a2u,
    DIVIDEND = 0x004204u,
    DIVISOR = 0x004206u,
    QUOTIENT = 0x004214u,
    REMAINDER = 0x004216u,
    WRAM_DATA = 0x002180u,
    WRAM_ADDR_LOW = 0x002181u,
    WRAM_ADDR_HIGH = 0x002182u,
    WRAM_ADDR_BANK = 0x002183u
};

typedef struct Bus {
    uint8_t *bytes;
    uint16_t dividend;
    uint8_t divisor;
    uint16_t quotient;
    uint8_t remainder;
    uint32_t wram_port;
} Bus;

typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned actor_resolves;
    unsigned actor_selects;
    unsigned random_calls;
    uint16_t random_result;
    unsigned reward_calls;
    uint16_t experience_gain;
    uint16_t gold_gain;
    uint32_t unexpected_target;
} ChildState;

static uint32_t Physical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16u);
    const uint16_t offset = (uint16_t)address;
    if (offset < 0x2000u &&
        (bank < 0x40u || (bank >= 0x80u && bank < 0xc0u)))
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address = Physical(address);
    if (address == QUOTIENT) return (uint8_t)bus->quotient;
    if (address == QUOTIENT + 1u) return (uint8_t)(bus->quotient >> 8u);
    if (address == REMAINDER) return bus->remainder;
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address = Physical(address);
    if (address == DIVIDEND) {
        bus->dividend = (uint16_t)((bus->dividend & 0xff00u) | value);
        return;
    }
    if (address == DIVIDEND + 1u) {
        bus->dividend = (uint16_t)((bus->dividend & 0x00ffu) | ((uint16_t)value << 8u));
        return;
    }
    if (address == DIVISOR) {
        bus->divisor = value;
        if (value) {
            bus->quotient = (uint16_t)(bus->dividend / value);
            bus->remainder = (uint8_t)(bus->dividend % value);
        } else {
            bus->quotient = 0xffffu;
            bus->remainder = (uint8_t)bus->dividend;
        }
        return;
    }
    if (address == WRAM_ADDR_LOW) {
        bus->wram_port = (bus->wram_port & 0x1ff00u) | value;
        return;
    }
    if (address == WRAM_ADDR_HIGH) {
        bus->wram_port = (bus->wram_port & 0x100ffu) | ((uint32_t)value << 8u);
        return;
    }
    if (address == WRAM_ADDR_BANK) {
        bus->wram_port = (bus->wram_port & 0x0ffffu) | ((uint32_t)(value & 1u) << 16u);
        return;
    }
    if (address == WRAM_DATA) {
        bus->bytes[0x7e0000u + (bus->wram_port & 0x1ffffu)] = value;
        bus->wram_port = (bus->wram_port + 1u) & 0x1ffffu;
        return;
    }
    bus->bytes[address] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    (void)site;
    if (target == 0x85d9c9u) {
        ++child->actor_resolves;
        const Lufia2ExecutionResult resolved =
            Lufia2BattleEffectRecord(child->memory, cpu);
        if (resolved.flow != LUFIA2_EXECUTION_RETURNED) return 0u;
    } else if (target == 0x81b2b5u) {
        ++child->actor_selects;
        cpu->x = (uint16_t)(ACTOR & 0xffffu);
    } else if (target == 0x81b2dbu) {
        /* Per-actor staging child before the hardware divide/random fraction. */
    } else if (target == 0x85dceau) {
        ++child->random_calls;
        child->memory->write_byte(child->memory->context, 0x0054u,
                                  (uint8_t)cpu->accumulator);
        child->memory->write_byte(child->memory->context, 0x0055u,
                                  (uint8_t)(cpu->accumulator >> 8u));
        LoadA16(cpu, child->random_result);
    } else if (target == 0x81fbdbu) {
        ++child->reward_calls;
        child->memory->write_byte(child->memory->context, 0x09fcu,
                                  (uint8_t)child->experience_gain);
        child->memory->write_byte(child->memory->context, 0x09fdu,
                                  (uint8_t)(child->experience_gain >> 8u));
        child->memory->write_byte(child->memory->context, 0x09feu,
                                  (uint8_t)child->gold_gain);
        child->memory->write_byte(child->memory->context, 0x09ffu,
                                  (uint8_t)(child->gold_gain >> 8u));
    } else {
        child->unexpected_target = target;
        return 0u;
    }
    if (frame_size == 2u) SimulateRtsFrame(child->memory, cpu);
    else SimulateRtlFrame(child->memory, cpu);
    return 1u;
}

static void Prepare(Bus *bus, Lufia2CpuState *cpu, uint16_t hp, uint8_t status) {
    memset(bus->bytes, 0, BUS_SIZE);
    memset(cpu, 0, sizeof(*cpu));
    bus->dividend = 0u;
    bus->divisor = 0u;
    bus->quotient = 0u;
    bus->remainder = 0u;
    bus->wram_port = 0u;
    bus->bytes[ACTOR_STATUS] = status;
    bus->bytes[ACTOR_HP] = (uint8_t)hp;
    bus->bytes[ACTOR_HP + 1u] = (uint8_t)(hp >> 8u);
    bus->bytes[ACTOR_TICK_COUNT] = 0x34u;
    bus->bytes[ACTOR_IP] = 0x56u;
    bus->bytes[0x7e0000u] = 0x01u; /* ally slot 0 marker */
    bus->bytes[0x7e0001u] = 0x00u;
    bus->bytes[EFFECT_TABLE] = (uint8_t)PARTY_EFFECT_ROW;
    bus->bytes[EFFECT_TABLE + 1u] = (uint8_t)(PARTY_EFFECT_ROW >> 8u);
    bus->bytes[EFFECT_TABLE + 10u] = (uint8_t)ENEMY_EFFECT_ROW;
    bus->bytes[EFFECT_TABLE + 11u] = (uint8_t)(ENEMY_EFFECT_ROW >> 8u);
    cpu->stack = 0x1ff0u;
    cpu->data_bank = 0x00u;
    cpu->program_bank = 0x81u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
}

static int CheckUnmarked(const Lufia2Memory *memory, Bus *bus) {
    Lufia2CpuState cpu;
    ChildState child = {.memory = memory};
    Prepare(bus, &cpu, 100u, 0x00u);
    const Lufia2ExecutionResult result =
        Lufia2BattleApplyTargetStatusTick(memory, &cpu, Child, &child);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81c738u ||
        bus->bytes[ACTOR_HP] != 100u || bus->bytes[ACTOR_STATUS] != 0u ||
        child.actor_resolves != 1u || child.actor_selects != 1u ||
        child.random_calls != 0u || child.unexpected_target ||
        cpu.stack != 0x1ff0u || cpu.program_bank != 0x81u || cpu.data_bank != 0x00u) {
        fprintf(stderr, "unmarked status tick mismatch: flow=%u pc=$%06x HP=%u resolves=%u selects=%u random=%u target=$%06x\n",
                (unsigned)result.flow, result.pc, bus->bytes[ACTOR_HP],
                child.actor_resolves, child.actor_selects, child.random_calls,
                child.unexpected_target);
        return 0;
    }
    return 1;
}

static int CheckNonlethal(const Lufia2Memory *memory, Bus *bus) {
    Lufia2CpuState cpu;
    ChildState child = {.memory = memory};
    Prepare(bus, &cpu, 100u, 0x01u);
    const Lufia2ExecutionResult result =
        Lufia2BattleApplyTargetStatusTick(memory, &cpu, Child, &child);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81c738u ||
        bus->bytes[ACTOR_HP] != 98u || bus->bytes[ACTOR_HP + 1u] != 0u ||
        bus->bytes[ACTOR_STATUS] != 0x01u || bus->bytes[ACTOR_TICK_COUNT] != 0x34u ||
        bus->bytes[ACTOR_IP] != 0x56u || child.actor_resolves != 2u ||
        child.actor_selects != 1u || child.random_calls != 1u ||
        child.unexpected_target || bus->bytes[0x7e0002u] != 1u ||
        bus->bytes[0x7ff60cu] != 0x80u || bus->bytes[0x7ff60eu] != 0x04u ||
        bus->bytes[0x7ff610u] != 0xfeu || bus->bytes[0x7ff611u] != 0xffu ||
        cpu.stack != 0x1ff0u || cpu.data_bank != 0x00u) {
        fprintf(stderr, "nonlethal status tick mismatch: flow=%u pc=$%06x HP=%u status=$%02x resolves=%u selects=%u random=%u target=$%06x\n",
                (unsigned)result.flow, result.pc,
                (unsigned)(bus->bytes[ACTOR_HP] | ((uint16_t)bus->bytes[ACTOR_HP + 1u] << 8u)),
                bus->bytes[ACTOR_STATUS], child.actor_resolves, child.actor_selects,
                child.random_calls, child.unexpected_target);
        return 0;
    }
    return 1;
}

static int CheckLethal(const Lufia2Memory *memory, Bus *bus) {
    Lufia2CpuState cpu;
    ChildState child = {.memory = memory};
    Prepare(bus, &cpu, 1u, 0x01u);
    const Lufia2ExecutionResult result =
        Lufia2BattleApplyTargetStatusTick(memory, &cpu, Child, &child);
    const uint16_t tick_count = (uint16_t)(bus->bytes[ACTOR_TICK_COUNT] |
        ((uint16_t)bus->bytes[ACTOR_TICK_COUNT + 1u] << 8u));
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81c738u ||
        bus->bytes[ACTOR_HP] != 0u || bus->bytes[ACTOR_HP + 1u] != 0u ||
        bus->bytes[ACTOR_STATUS] != 0x04u || tick_count != 0x0035u ||
        bus->bytes[ACTOR_IP] != 0u || child.actor_resolves != 2u ||
        child.actor_selects != 1u || child.random_calls != 1u ||
        child.unexpected_target || bus->bytes[0x7e0002u] != 1u ||
        bus->bytes[0x7ff60cu] != 0x80u || bus->bytes[0x7ff60eu] != 0x04u ||
        bus->bytes[0x7ff610u] != 0xffu || bus->bytes[0x7ff611u] != 0xffu ||
        cpu.stack != 0x1ff0u || cpu.data_bank != 0x00u) {
        fprintf(stderr, "lethal status tick mismatch: flow=%u pc=$%06x HP=%u status=$%02x tick-count=$%04x IP=$%02x\n",
                (unsigned)result.flow, result.pc,
                (unsigned)(bus->bytes[ACTOR_HP] | ((uint16_t)bus->bytes[ACTOR_HP + 1u] << 8u)),
                bus->bytes[ACTOR_STATUS], tick_count, bus->bytes[ACTOR_IP]);
        return 0;
    }
    return 1;
}

static int CheckEnemyLethalRewards(const Lufia2Memory *memory, Bus *bus) {
    Lufia2CpuState cpu;
    ChildState child = {.memory = memory, .experience_gain = 5u, .gold_gain = 7u};
    Prepare(bus, &cpu, 1u, 0x01u);
    bus->bytes[0x7e0000u] = 0x80u;
    bus->bytes[0x7e0001u] = 0x01u;
    bus->bytes[0x7e1605u] = 0xfeu;
    bus->bytes[0x7e1606u] = 0xffu;
    bus->bytes[0x7e1607u] = 0x00u;
    bus->bytes[0x7e1608u] = 0x00u;
    bus->bytes[0x7e1609u] = 0x01u;
    bus->bytes[0x7e160au] = 0x00u;
    const Lufia2ExecutionResult result =
        Lufia2BattleApplyTargetStatusTick(memory, &cpu, Child, &child);
    const uint32_t experience = (uint32_t)bus->bytes[0x7e1605u] |
        ((uint32_t)bus->bytes[0x7e1606u] << 8u) |
        ((uint32_t)bus->bytes[0x7e1607u] << 16u);
    const uint32_t gold = (uint32_t)bus->bytes[0x7e1608u] |
        ((uint32_t)bus->bytes[0x7e1609u] << 8u) |
        ((uint32_t)bus->bytes[0x7e160au] << 16u);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81c738u ||
        bus->bytes[ACTOR_HP] != 0u || bus->bytes[ACTOR_STATUS] != 0x04u ||
        experience != 0x010003u || gold != 0x000107u ||
        child.actor_resolves != 2u || child.actor_selects != 1u ||
        child.random_calls != 1u || child.reward_calls != 1u ||
        child.unexpected_target || bus->bytes[0x7e0002u] != 1u ||
        bus->bytes[0x7ff6a2u] != 0x80u || bus->bytes[0x7ff6a4u] != 0x04u ||
        bus->bytes[0x7ff6a6u] != 0xffu || bus->bytes[0x7ff6a7u] != 0xffu ||
        cpu.stack != 0x1ff0u || cpu.data_bank != 0x00u) {
        fprintf(stderr, "enemy lethal rewards mismatch: flow=%u pc=$%06x HP=%u status=$%02x XP=$%06x gold=$%06x reward-calls=%u\n",
                (unsigned)result.flow, result.pc, bus->bytes[ACTOR_HP],
                bus->bytes[ACTOR_STATUS], experience, gold, child.reward_calls);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int ok = CheckUnmarked(&memory, &bus) && CheckNonlethal(&memory, &bus) &&
                   CheckLethal(&memory, &bus) &&
                   CheckEnemyLethalRewards(&memory, &bus);
    if (ok)
        printf("battle status tick apply checks: 4 passed (unmarked skip, nonlethal tick, ally downed transition, enemy reward addition)\n");
    free(bus.bytes);
    return ok ? 0 : 1;
}
