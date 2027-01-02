#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include "lufia2/item.h"
#include "lufia2/menu.h"
#include "battle/battle_internal.h"
#include "system/wram.h"

enum { BUS_SIZE = 1 << 24, CAPSULE_RECORD = 0x10dfu,
       CAPSULE_EXPERIENCE = 0x113eu, REWARD = 0x1605u };

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint8_t multiply_high;
} Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    bool actual_learn;
    bool invalid_skill;
    unsigned capsule_level_calls;
    unsigned learn_calls;
    unsigned level_message_calls;
    unsigned experience_message_calls;
    unsigned stat_message_calls;
    unsigned skill_message_calls;
    unsigned indexed_skill_message_calls;
    unsigned inventory_receive_calls;
    unsigned item_reward_line_calls;
    unsigned generic_calls;
    bool actual_inventory_receive;
} ChildState;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16u);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return 0x7e0000u + offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4217u) return bus->multiply_high;
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4202u) {
        bus->multiply_a = value;
    } else if ((address & 0xffffu) == 0x4203u) {
        bus->multiply_high = (uint8_t)(((uint16_t)bus->multiply_a * value) >> 8u);
    }
    bus->bytes[Canonical(address)] = value;
}

static uint32_t Read24(const Bus *bus, uint32_t address) {
    return (uint32_t)bus->bytes[Canonical(address)] |
        ((uint32_t)bus->bytes[Canonical(address + 1u)] << 8u) |
        ((uint32_t)bus->bytes[Canonical(address + 2u)] << 16u);
}

static void Write24(Bus *bus, uint32_t address, uint32_t value) {
    for (unsigned i = 0u; i < 3u; ++i)
        Write(bus, address + i, (uint8_t)(value >> (8u * i)));
}

static uint8_t ReceiveChild(void *context, Lufia2CpuState *cpu, uint32_t target,
                            uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    if (target == 0x81f1c5u && site == 0x81f092u && frame_size == 3u) {
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x81f0a2u && site == 0x81f096u && frame_size == 2u) {
        const Lufia2ExecutionResult added = Lufia2InventoryAdd(state->memory, cpu);
        if (added.flow != LUFIA2_EXECUTION_RETURNED) return 0u;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    return 0u;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (target == 0x82cd83u) {
        ++state->capsule_level_calls;
        /* Two source-level level-up iterations, then threshold reached. */
        cpu->carry = state->capsule_level_calls >= 3u;
    } else if (target == 0x82cd1fu) {
        ++state->learn_calls;
        if (state->actual_learn) {
            cpu->program_bank = 0x82u;
            const Lufia2ExecutionResult learn =
                Lufia2CapsuleTryLearn(state->memory, cpu);
            if (learn.flow != LUFIA2_EXECUTION_RETURNED) return 0u;
        } else {
            cpu->carry = 1u; /* no skill-message branch */
        }
    } else if (target == 0x8595c6u && state->actual_learn) {
        ++state->indexed_skill_message_calls;
        cpu->program_bank = 0x85u;
        const Lufia2ExecutionResult message =
            Lufia2BattleLoadIndexedMessage(state->memory, cpu);
        if (message.flow != LUFIA2_EXECUTION_RETURNED) return 0u;
    } else if (target == 0x81dde7u) {
        if (cpu->y == 0xf103u) ++state->level_message_calls;
        if (cpu->y == 0xf0b3u) ++state->experience_message_calls;
        if (cpu->y == 0xf087u) ++state->item_reward_line_calls;
        if (cpu->y == 0xf1cdu) ++state->skill_message_calls;
        for (unsigned i = 0u; i < 7u; ++i)
            if (cpu->y == (uint16_t[]){0xf118u,0xf134u,0xf150u,0xf169u,
                                      0xf182u,0xf19bu,0xf1b4u}[i])
                ++state->stat_message_calls;
    } else if (target == 0x81f085u && state->actual_inventory_receive) {
        ++state->inventory_receive_calls;
        const Lufia2ExecutionResult received = Lufia2InventoryReceive(
            state->memory, cpu, ReceiveChild, state);
        if (received.flow != LUFIA2_EXECUTION_RETURNED) return 0u;
    } else {
        ++state->generic_calls;
    }
    if (frame_size == 2u)
        SimulateRtsFrame(state->memory, cpu);
    else
        SimulateRtlFrame(state->memory, cpu);
    return 1u;
}

static int Check(bool condition, const char *label) {
    if (condition) return 0;
    fprintf(stderr, "FAIL: %s\n", label);
    return 1;
}

static int Run(bool capsule_enabled, bool downed, bool near_maximum,
               bool actual_learn, bool invalid_skill) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState state = { .memory = &memory, .actual_learn = actual_learn,
                         .invalid_skill = invalid_skill };

    /* Empty party slots let the real parent reach its Capsule result path. */
    Write(&bus, WRAM_MENU_PARTY_FIRST_ID, 0u);
    for (unsigned i = 0u; i < WRAM_BATTLE_PARTY_RECORDS_COUNT; ++i) {
        Write(&bus, WRAM_BATTLE_PARTY_IDS + i, 0u);
        Write(&bus, WRAM_BATTLE_PARTY_RECORDS + 2u * i, 0u);
        Write(&bus, WRAM_BATTLE_PARTY_RECORDS + 2u * i + 1u, 0u);
    }
    Write(&bus, WRAM_UNK_7E0A7F, capsule_enabled ? 0u : 0xffu);
    Write(&bus, 0x0a88u, (uint8_t)CAPSULE_RECORD);
    Write(&bus, 0x0a89u, (uint8_t)(CAPSULE_RECORD >> 8u));
    Write(&bus, CAPSULE_RECORD + BATTLE_BATTLER_STATUS,
          downed ? BATTLE_STATUS_DOWNED : 0u);
    const uint32_t initial_experience = near_maximum ? 0x98967fu : 0x000320u;
    const uint32_t reward = near_maximum ? 1u : 0x001234u;
    for (unsigned i = 0u; i < 3u; ++i) {
        Write(&bus, CAPSULE_EXPERIENCE + i,
              (uint8_t)(initial_experience >> (8u * i)));
        Write(&bus, WRAM_BATTLE_EXPERIENCE_REWARD + i,
              (uint8_t)(reward >> (8u * i)));
    }
    if (actual_learn) {
        /* Synthetic one-Capsule record, slot mask and two deterministic RNG bytes. */
        Write(&bus, 0x11a3u, 0u);
        Write(&bus, 0x11a4u, 1u);
        Write(&bus, 0x11cau, 0u);
        Write(&bus, 0x11cbu, 0u);
        Write(&bus, 0x97dcb8u, 0x10u);
        Write(&bus, 0x97dcb9u, 0x00u);
        Write(&bus, 0x8ed8c3u, 0x01u);
        Write(&bus, 0x8ed8c4u, 0x00u);
        Write(&bus, 0x97dcdau, invalid_skill ? 78u : 5u);
        Write(&bus, 0xa5df0au, 0x00u);
        Write(&bus, 0xa5df0bu, 0x01u);
        Write(&bus, 0xa5e000u, 'C');
        Write(&bus, 0xa5e001u, 'A');
        Write(&bus, 0xa5e002u, 'P');
        Write(&bus, 0xa5e003u, 'S');
        Write(&bus, 0xa5e004u, 0u);
        Write(&bus, 0x7e0522u, 0u);
        Write(&bus, 0x7e0523u, 0u);
        Write(&bus, 0x7e0559u, 0u);
    }

    const Lufia2ExecutionResult result =
        Lufia2BattleResults(&memory, &cpu, Child, &state);
    int failures = 0;
    if (invalid_skill) {
        failures |= Check(result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
                          result.pc == 0x81dcc4u,
                          "out-of-range learned skill unwinds at indexed-message call");
        failures |= Check(state.learn_calls == 1u &&
                          state.indexed_skill_message_calls == 1u &&
                          state.skill_message_calls == 0u &&
                          Read(&bus, 0x7e0559u) == 2u && Read(&bus, 0x11cau) == 1u,
                          "invalid skill keeps learned flag but stops before result line");
        failures |= Check(Read(&bus, WRAM_BATTLE_MESSAGE_COUNT) == 0u,
                          "rejected skill index leaves message count untouched");
        free(bus.bytes);
        return failures;
    }
    failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                      result.pc == 0x81dd7eu, "battle result returns");
    failures |= Check(cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu,
                      "caller stack and data bank restore");
    if (capsule_enabled && !downed) {
        failures |= Check(state.capsule_level_calls == 3u,
                          "level loop repeats through carry-set exit");
        failures |= Check(state.level_message_calls == 2u,
                          "one level message per carry-clear iteration");
        failures |= Check(state.learn_calls == 1u,
                          "learn attempt runs once after level loop");
        if (actual_learn) {
            failures |= Check(state.skill_message_calls == 1u,
                              "successful actual skill learn shows message once");
            failures |= Check(state.indexed_skill_message_calls == 1u &&
                              Read(&bus, WRAM_BATTLE_MESSAGE_COUNT) == 1u,
                              "actual indexed skill-name loader runs once");
            failures |= Check(Read(&bus, WRAM_TEXT_WAIT_ACTOR) == 'C' &&
                              Read(&bus, WRAM_TEXT_WAIT_ACTOR + 1u) == 'A' &&
                              Read(&bus, WRAM_TEXT_WAIT_ACTOR + 2u) == 'P' &&
                              Read(&bus, WRAM_TEXT_WAIT_ACTOR + 3u) == 'S' &&
                              Read(&bus, WRAM_TEXT_WAIT_ACTOR + 4u) == 0u,
                              "indexed skill name is copied and terminated");
            failures |= Check(Read(&bus, 0x7e0559u) == 2u,
                              "actual skill learn consumes two RNG bytes");
            failures |= Check(Read(&bus, 0x11cau) == 1u,
                              "actual skill learn stores learned mask");
        }
        failures |= Check(state.experience_message_calls == 1u,
                          "remaining-experience message runs once");
        failures |= Check(Read24(&bus, CAPSULE_EXPERIENCE) ==
                          (near_maximum ? 0x98967fu : 0x001554u),
                          near_maximum ? "experience clamps at 9,999,999" :
                          "24-bit reward added to Capsule record");
    } else {
        failures |= Check(state.capsule_level_calls == 0u && state.learn_calls == 0u,
                          "inactive/downed Capsule skips progression");
        failures |= Check(Read24(&bus, CAPSULE_EXPERIENCE) == 0x000320u,
                          "inactive/downed Capsule experience unchanged");
    }
    free(bus.bytes);
    return failures;
}

static int RunGoldRewardScale(const char *label, uint8_t mode_bits,
                              uint32_t initial_gold,
                              uint32_t reward, uint32_t expected_gold) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState state = { .memory = &memory };

    /* Empty party and absent Capsule isolate the result parent's gold path. */
    Write(&bus, WRAM_MENU_PARTY_FIRST_ID, 0u);
    for (unsigned i = 0u; i < WRAM_BATTLE_PARTY_RECORDS_COUNT; ++i) {
        Write(&bus, WRAM_BATTLE_PARTY_IDS + i, 0u);
        Write(&bus, WRAM_BATTLE_PARTY_RECORDS + 2u * i, 0u);
        Write(&bus, WRAM_BATTLE_PARTY_RECORDS + 2u * i + 1u, 0u);
    }
    Write(&bus, WRAM_UNK_7E0A7F, 0xffu);
    Write(&bus, WRAM_UNK_7E0B51, mode_bits);
    Write24(&bus, WRAM_GOLD, initial_gold);
    Write24(&bus, WRAM_BATTLE_GOLD_REWARD, reward);

    const Lufia2ExecutionResult result =
        Lufia2BattleResults(&memory, &cpu, Child, &state);
    const uint32_t actual_gold = Read24(&bus, WRAM_GOLD);
    const bool ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81dd7eu && actual_gold == expected_gold &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    if (!ok) {
        fprintf(stderr, "FAIL gold reward %s: bits=$%02X initial=%u reward=%u got=%u expected=%u flow=%u pc=$%06X\n",
                label, mode_bits, initial_gold, reward, actual_gold,
                expected_gold, (unsigned)result.flow, result.pc);
    }
    free(bus.bytes);
    return ok ? 0 : 1;
}

static int RunBattleItemReward(const char *label, bool inventory_full,
                               uint16_t expected_remaining,
                               unsigned expected_item_lines) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState state = { .memory = &memory, .actual_inventory_receive = true };

    Write(&bus, WRAM_MENU_PARTY_FIRST_ID, 0u);
    for (unsigned i = 0u; i < WRAM_BATTLE_PARTY_RECORDS_COUNT; ++i) {
        Write(&bus, WRAM_BATTLE_PARTY_IDS + i, 0u);
        Write(&bus, WRAM_BATTLE_PARTY_RECORDS + 2u * i, 0u);
        Write(&bus, WRAM_BATTLE_PARTY_RECORDS + 2u * i + 1u, 0u);
    }
    Write(&bus, WRAM_UNK_7E0A7F, 0xffu);
    Write(&bus, WRAM_BATTLE_ITEM_REWARD, 0x05u);
    Write(&bus, WRAM_BATTLE_ITEM_REWARD + 1u, 0x02u); /* item 5, quantity 1 */
    if (inventory_full) {
        for (unsigned slot = 0u; slot < 96u; ++slot) {
            const uint16_t item_id = (uint16_t)(100u + slot);
            Write(&bus, 0x0a8du + 2u * slot, (uint8_t)item_id);
            Write(&bus, 0x0a8eu + 2u * slot, (uint8_t)(item_id >> 8u));
        }
    }

    const Lufia2ExecutionResult result =
        Lufia2BattleResults(&memory, &cpu, Child, &state);
    const uint16_t remaining = (uint16_t)(Read(&bus, WRAM_ITEM_RECORD_ID) |
        ((uint16_t)Read(&bus, WRAM_ITEM_RECORD_ID + 1u) << 8u));
    const bool ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81dd7eu && state.inventory_receive_calls == 1u &&
        state.item_reward_line_calls == expected_item_lines &&
        remaining == expected_remaining && cpu.stack == 0x1ff0u &&
        cpu.data_bank == 0x7eu;
    if (!ok) {
        fprintf(stderr, "FAIL battle item reward %s: receive=%u lines=%u/%u remaining=$%04X/$%04X flow=%u pc=$%06X\n",
                label, state.inventory_receive_calls, state.item_reward_line_calls,
                expected_item_lines, remaining, expected_remaining,
                (unsigned)result.flow, result.pc);
    }
    free(bus.bytes);
    return ok ? 0 : 1;
}

int main(void) {
    int failures = Run(true, false, false, false, false) |
        Run(true, false, true, false, false) |
        Run(false, false, false, false, false) |
        Run(true, true, false, false, false) |
        Run(true, false, false, true, false) |
        Run(true, false, false, true, true) |
        RunGoldRewardScale("unscaled", 0u, 11u, 100u, 111u) |
        RunGoldRewardScale("scaled", 1u, 11u, 100u, 411u) |
        RunGoldRewardScale("clamped", 2u, 0u, 3000000u, 9999999u) |
        RunBattleItemReward("empty inventory", false, 0u, 1u) |
        RunBattleItemReward("full inventory", true, 0x0205u, 0u);
    if (failures) return 1;
    puts("battle rewards: Capsule progression, gold scaling, and actual inventory-receive paths passed");
    return 0;
}
