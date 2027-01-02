#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, ACTOR_MARKER = 0x7ff44eu,
       ENEMY_POINTER_TABLE = 0x859ecau, CHARACTER_TABLE = 0x9685c0u,
       BATTLER_RECORD = 0x7e3000u, CHARACTER_ID = 0x37u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState { const Lufia2Memory *memory; unsigned target_lookups;
                            unsigned character_lookups; unsigned vm_calls;
                            uint16_t vm_pointer; uint16_t vm_action_code;
                            uint16_t vm_action_argument; uint16_t vm_cursor;
                            uint8_t vm_bank; uint8_t execute_vm;
                            uint16_t last_target_pointer; } ChildState;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (bank >= 0x80u && bank <= 0xbfu && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[CanonicalAddress(address)];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[CanonicalAddress(address)] = value;
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}
static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
        ((uint16_t)Read(bus, address + 1u) << 8));
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (target == 0x81c5cfu) {
        const Lufia2ExecutionResult result =
            Lufia2BattleTargetPointer(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81c5ffu)
            return 0u;
        state->last_target_pointer = cpu->x;
        ++state->target_lookups;
        SimulateRtsFrame(state->memory, cpu);
    } else if (target == 0x81fce2u) {
        const Lufia2ExecutionResult result =
            Lufia2CharacterSpritePointer(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81fcffu)
            return 0u;
        ++state->character_lookups;
        SimulateRtlFrame(state->memory, cpu);
    } else if (target == 0x81fac9u) {
        const Lufia2ExecutionResult result =
            Lufia2BattleRunRelativeScript(state->memory, cpu, Child, state);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81faf4u)
            return 0u;
        SimulateRtlFrame(state->memory, cpu);
    } else if (target == 0x85b452u) {
        ++state->vm_calls;
        state->vm_pointer = Read16((Bus *)state->memory->context, 0x00bbu);
        state->vm_bank = Read(state->memory->context, 0x00bdu);
        if (state->execute_vm) {
            const Lufia2ExecutionResult script = Lufia2BattleScript(
                state->memory, cpu);
            if (script.flow != LUFIA2_EXECUTION_RETURNED ||
                script.pc != 0x85b482u) return 0u;
            state->vm_action_code = Read16(state->memory->context, 0x7ff454u);
            state->vm_action_argument = Read16(state->memory->context, 0x7ff456u);
            state->vm_cursor = Read16(state->memory->context, 0x0000bbu);
        }
        SimulateRtlFrame(state->memory, cpu);
    } else {
        return 0u;
    }
    return frame_size == 2u || frame_size == 3u;
}

typedef struct PreparedState {
    ChildState script;
    unsigned action_loads;
    unsigned target_records;
    unsigned dispatch_calls;
    unsigned run_action_calls;
    uint8_t actor_marker;
} PreparedState;

static uint8_t PreparedChild(void *context, Lufia2CpuState *cpu,
                             uint32_t target, uint32_t site,
                             uint8_t frame_size) {
    PreparedState *state = context;
    const Lufia2Memory *memory = state->script.memory;
    Bus *bus = memory->context;
    if (target == 0x85ccceu && site == 0x81a79au && frame_size == 3u) {
        ++state->action_loads;
        cpu->accumulator = state->actor_marker ? state->actor_marker : 0x82u;
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x81b2b5u && frame_size == 3u) {
        const Lufia2ExecutionResult record = Lufia2BattleTargetRecord(memory, cpu);
        if (record.flow != LUFIA2_EXECUTION_RETURNED || record.pc != 0x81b2dau)
            return 0u;
        ++state->target_records;
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x85cdd0u && site == 0x81a815u && frame_size == 3u) {
        Write16(bus, 0x7ff450u, 1u);
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x81b1c9u && site == 0x81a823u && frame_size == 3u) {
        const Lufia2ExecutionResult script = Lufia2BattleRunBattlerScript(
            memory, cpu, Child, &state->script);
        if (script.flow != LUFIA2_EXECUTION_RETURNED || script.pc != 0x81b1f6u)
            return 0u;
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x85cd8cu && site == 0x81a832u && frame_size == 3u) {
        ++state->dispatch_calls;
        Write16(bus, 0x7ff450u, 1u);
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x81a832u && site == 0x81a82cu && frame_size == 3u) {
        const Lufia2ExecutionResult action = Lufia2BattleDispatchAction(
            memory, cpu, PreparedChild, state);
        if (action.flow != LUFIA2_EXECUTION_RETURNED || action.pc != 0x81ab0bu)
            return 0u;
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x81b228u && site == 0x81a841u && frame_size == 2u) {
        cpu->accumulator = 1u;
        SimulateRtsFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x81b057u && site == 0x81ab07u && frame_size == 3u) {
        ++state->run_action_calls;
        Write8(memory, 0x970a5bu, 1u); /* controlled disabled-action input */
        const Lufia2ExecutionResult action = Lufia2BattleRunActorAction(
            memory, cpu, PreparedChild, state);
        if (action.flow != LUFIA2_EXECUTION_RETURNED || action.pc != 0x81b089u)
            return 0u;
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    fprintf(stderr, "unexpected prepared child target=$%06X site=$%06X frame=%u\n",
            target, site, frame_size);
    return 0u;
}

static int RunPreparedActionCase(uint8_t status) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    PreparedState state = {.script = {.memory = &memory, .execute_vm = 1u}};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.accumulator = 0x82u;
    for (unsigned index = 0u; index < 6u; ++index)
        Write16(&bus, 0x859ec8u + 2u * index, 0x3000u);
    for (unsigned index = 0u; index < 11u; ++index)
        Write16(&bus, 0x970a64u + 2u * index, 0x3000u);
    Write16(&bus, 0x973000u + 0x4au, 0x4567u);
    Write(&bus, 0x973000u + 0x50u, CHARACTER_ID);
    Write16(&bus, CHARACTER_TABLE + 2u * CHARACTER_ID, 0x2000u);
    Write(&bus, 0x973000u + 0x0fu, status);
    Write16(&bus, 0x85b483u, 0xb473u);
    Write16(&bus, 0x85b4c5u, 0xb93du);
    Write16(&bus, 0x81a867u + 5u * 2u, 0xab07u);
    Write(&bus, 0x96eb27u, 0x21u);
    Write(&bus, 0x96eb28u, 0x02u);
    Write(&bus, 0x96eb29u, 0x01u);
    Write(&bus, 0x96eb2au, 0x33u);
    Write(&bus, 0x96eb2bu, 0x00u);
    Write(&bus, 0x96eb2cu, 0x07u);
    Write(&bus, 0x96eb2du, 0x00u);
    Write16(&bus, 0x7ff456u, 0xbbbbu);

    const Lufia2ExecutionResult result = Lufia2BattlePrepareAction(
        &memory, &cpu, PreparedChild, &state);
    const uint8_t should_skip = (status & 0x2cu) != 0u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == (should_skip ? 0x81a7e2u : 0x81a831u) && state.action_loads == 1u &&
        state.target_records == (should_skip ? 1u : 2u) &&
        state.script.target_lookups == (should_skip ? 0u : 1u) &&
        (should_skip || (state.script.last_target_pointer == 0x3000u &&
        state.script.character_lookups == 1u && state.script.vm_calls == 1u &&
        state.script.vm_action_code == 5u && state.script.vm_action_argument == 0xbbbbu &&
        state.script.vm_cursor == 0xeb2eu && state.dispatch_calls == 1u &&
        state.run_action_calls == 1u && Read16(&bus, 0x7e0a5du) == 1u)) &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x81u &&
        cpu.data_bank == 0x97u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal && cpu.direct_page == 0u;
    if (!ok) {
        fprintf(stderr, "prepared action flow=%u/$%06X loads=%u target=%u script=%u/%u/$%04X cursor=$%04X dispatch=%u run=%u request=$%04X\n",
                result.flow, result.pc, state.action_loads, state.target_records,
                state.script.vm_calls, state.script.vm_action_code,
                state.script.vm_action_argument, state.script.vm_cursor,
                state.dispatch_calls, state.run_action_calls, Read16(&bus, 0x7e0a5du));
        fprintf(stderr, "record=$%04X actor=$%02X pointer=$%04X/$%02X chars=%u script-base=$%04X rec-offset=$%04X\n",
                Read16(&bus, 0x97304au), Read(&bus, 0x7ff44eu),
                Read16(&bus, 0x7e0a42u), Read(&bus, 0x7e0a44u),
                state.script.character_lookups, state.script.vm_pointer,
                Read16(&bus, 0x97304au));
        fprintf(stderr, "target pointer returned=$%04X table=$%04X/$%04X/$%04X\n",
                state.script.last_target_pointer, Read16(&bus, 0x859ec8u),
                Read16(&bus, 0x859ecau), Read16(&bus, 0x859eccu));
    }
    free(bus.bytes);
    return ok;
}

typedef struct TurnState {
    PreparedState prepared;
    unsigned calls;
    unsigned enemy_loads;
    unsigned prepare_actions;
    unsigned followups;
    unsigned after_queue;
    uint8_t followup_carry;
} TurnState;

static uint8_t TurnChild(void *context, Lufia2CpuState *cpu, uint32_t target,
                         uint32_t site, uint8_t frame_size) {
    TurnState *state = context;
    const Lufia2Memory *memory = state->prepared.script.memory;
    ++state->calls;
    if (target == 0x81c2e3u && site == 0x81890au && frame_size == 2u) {
        SimulateRtsFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x81dee9u && frame_size == 2u) {
        SimulateRtsFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x859dd4u && frame_size == 3u) {
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x85ec81u && frame_size == 3u) {
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x85cdaau && site == 0x818925u && frame_size == 3u) {
        ++state->enemy_loads;
        state->prepared.actor_marker = (uint8_t)cpu->accumulator;
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x81a79au && site == 0x81892bu && frame_size == 2u) {
        ++state->prepare_actions;
        const uint8_t saved_bank = cpu->data_bank;
        cpu->data_bank = 0x97u;
        const Lufia2ExecutionResult prepared = Lufia2BattlePrepareAction(
            memory, cpu, PreparedChild, &state->prepared);
        cpu->data_bank = saved_bank;
        if (prepared.flow != LUFIA2_EXECUTION_RETURNED || prepared.pc != 0x81a831u)
            return 0u;
        SimulateRtsFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x8593b7u && site == 0x81892eu && frame_size == 3u) {
        ++state->followups;
        cpu->carry = state->followup_carry;
        SimulateRtlFrame(memory, cpu);
        return 1u;
    }
    if (target == 0x81c600u && site == 0x818940u && frame_size == 2u) {
        ++state->after_queue;
        SimulateRtsFrame(memory, cpu);
        return 1u;
    }
    if ((target == 0x859099u && site == 0x818943u) ||
        (target == 0x858f67u && site == 0x818947u)) {
        ++state->after_queue;
        SimulateRtlFrame(memory, cpu);
        return frame_size == 3u;
    }
    fprintf(stderr, "unexpected turn child target=$%06X site=$%06X frame=%u\n",
            target, site, frame_size);
    return 0u;
}

static int RunTurnExecutorCase(uint8_t followup_carry) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    TurnState state = {
        .prepared = {.script = {.memory = &memory, .execute_vm = 1u}},
        .followup_carry = followup_carry
    };
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    for (unsigned index = 0u; index < 6u; ++index)
        Write16(&bus, 0x859ec8u + 2u * index, 0x3000u);
    for (unsigned index = 0u; index < 11u; ++index)
        Write16(&bus, 0x970a64u + 2u * index, 0x3000u);
    Write16(&bus, 0x97304au, 0x4567u);
    Write(&bus, 0x973050u, CHARACTER_ID);
    Write(&bus, 0x97300fu, 0u);
    Write16(&bus, CHARACTER_TABLE + 2u * CHARACTER_ID, 0x2000u);
    Write16(&bus, 0x85b483u, 0xb473u);
    Write16(&bus, 0x85b4c5u, 0xb93du);
    Write16(&bus, 0x81a867u + 5u * 2u, 0xab07u);
    Write(&bus, 0x96eb27u, 0x21u);
    Write(&bus, 0x96eb28u, 0x02u);
    Write(&bus, 0x96eb29u, 0x01u);
    Write(&bus, 0x96eb2au, 0x33u);
    Write(&bus, 0x96eb2bu, 0x00u);
    Write(&bus, 0x96eb2cu, 0x07u);
    Write(&bus, 0x96eb2du, 0x00u);
    Write16(&bus, 0x7ff456u, 0xbbbbu);
    Write(&bus, 0x7e1b8cu, 0xffu); /* invalidated queue entry */
    Write16(&bus, 0x7e1b8du, 0x1357u);
    Write(&bus, 0x7e1b8fu, 0x82u);
    Write16(&bus, 0x7e1b90u, 0x2468u);
    Write(&bus, 0x7e1b92u, 0x83u);
    Write16(&bus, 0x7e1b93u, 0x369cu);
    Write(&bus, 0x7e1b95u, 0u);

    const Lufia2ExecutionResult result = Lufia2BattleExecuteTurns(
        &memory, &cpu, TurnChild, &state);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81895du &&
        state.enemy_loads == (followup_carry ? 1u : 2u) &&
        state.prepare_actions == (followup_carry ? 1u : 2u) &&
        state.followups == (followup_carry ? 1u : 2u) &&
        state.after_queue == (followup_carry ? 0u : 3u) &&
        state.prepared.action_loads == (followup_carry ? 1u : 2u) &&
        state.prepared.target_records == (followup_carry ? 2u : 4u) &&
        state.prepared.script.vm_calls == (followup_carry ? 1u : 2u) &&
        state.prepared.script.vm_action_code == 5u &&
        state.prepared.dispatch_calls == (followup_carry ? 1u : 2u) &&
        state.prepared.run_action_calls == (followup_carry ? 1u : 2u) &&
        Read16(&bus, 0x0000d5u) == (followup_carry ? 0x1b8fu : 0x1b95u) &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x81u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal && cpu.direct_page == 0u;
    if (!ok) {
        fprintf(stderr, "turn executor flow=%u/$%06X children=%u load=%u prepare=%u followup=%u post=%u vm=%u type=%u dispatch=%u run=%u queue=$%04X\n",
                result.flow, result.pc, state.calls, state.enemy_loads,
                state.prepare_actions, state.followups, state.after_queue,
                state.prepared.script.vm_calls, state.prepared.script.vm_action_code,
                state.prepared.dispatch_calls, state.prepared.run_action_calls,
                Read16(&bus, 0x0000d5u));
    }
    free(bus.bytes);
    return ok;
}

static int RunCase(uint16_t script_offset, uint16_t expected_pointer,
                   uint8_t expected_bank, unsigned expected_character_lookups,
                   uint8_t execute_vm) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {.memory = &memory, .execute_vm = execute_vm};

    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, ACTOR_MARKER, 0x82u); /* enemy slot 1 */
    Write16(&bus, ENEMY_POINTER_TABLE, 0u);
    Write16(&bus, ENEMY_POINTER_TABLE, 0u);
    Write16(&bus, 0x859ecau, 0x3000u);
    Write16(&bus, BATTLER_RECORD + 0x4au, script_offset);
    Write(&bus, BATTLER_RECORD + 0x50u, CHARACTER_ID);
    Write16(&bus, CHARACTER_TABLE + 2u * CHARACTER_ID, 0x2000u);
    if (execute_vm) {
        Write16(&bus, 0x85b483u, 0xb473u); /* opcode $00 end */
        Write16(&bus, 0x85b4d3u, 0xba64u); /* opcode $28 sets request 1/0 */
        Write(&bus, 0x96eb27u, 0x28u);
        Write(&bus, 0x96eb28u, 0x00u);
        Write16(&bus, 0x7ff454u, 0xa5a5u);
        Write16(&bus, 0x7ff456u, 0xbbbbu);
    }

    const Lufia2ExecutionResult result =
        Lufia2BattleRunBattlerScript(&memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81b1f6u && child.target_lookups == 1u &&
        child.character_lookups == expected_character_lookups && child.vm_calls == 1u &&
        child.vm_pointer == expected_pointer && child.vm_bank == expected_bank &&
        (!execute_vm || (child.vm_action_code == 1u &&
          child.vm_action_argument == 0u && child.vm_cursor == 0xeb29u &&
          Read(&bus, 0x7e0a5bu) == 0u)) &&
        Read16(&bus, 0x7e0a42u) == (expected_character_lookups ? 0xa5c0u : 0u) &&
        Read(&bus, 0x7e0a44u) == expected_bank && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr, "enemy script offset=$%04X result=%u/$%06X target=%u char=%u vm=%u ptr=$%04X/$%02X expected=$%04X/$%02X\n",
                script_offset, result.flow, result.pc, child.target_lookups,
                child.character_lookups, child.vm_calls, child.vm_pointer,
                child.vm_bank, expected_pointer, expected_bank);
    }
    free(bus.bytes);
    return ok;
}

static int RunConfiguredCase(uint16_t script_offset, uint16_t base,
                             uint8_t bank, uint16_t expected_pointer,
                             uint8_t expected_bank) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {.memory = &memory};

    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write16(&bus, 0x7e1124u, base);
    Write(&bus, 0x7e1126u, bank);
    Write16(&bus, 0x7e1129u, script_offset);

    const Lufia2ExecutionResult result =
        Lufia2BattleRunConfiguredScript(&memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81b1c8u && child.target_lookups == 0u &&
        child.character_lookups == 0u && child.vm_calls == 1u &&
        child.vm_pointer == expected_pointer && child.vm_bank == expected_bank &&
        Read16(&bus, 0x7e0a42u) == (script_offset ? base : 0u) &&
        Read(&bus, 0x7e0a44u) == expected_bank && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u;
    if (!ok) {
        fprintf(stderr, "configured script offset=$%04X result=%u/$%06X vm=%u ptr=$%04X/$%02X expected=$%04X/$%02X\n",
                script_offset, result.flow, result.pc, child.vm_calls,
                child.vm_pointer, child.vm_bank, expected_pointer, expected_bank);
    }
    free(bus.bytes);
    return ok;
}

static int RunRelativeScriptCase(uint16_t base, uint8_t bank, uint16_t offset,
                                 uint16_t expected_pointer, unsigned expected_calls) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {.memory = &memory};

    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0xa55au;
    cpu.x = 0x1357u;
    cpu.y = offset;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.carry = 1u;
    cpu.overflow = 1u;
    Write16(&bus, 0x7e0a42u, base);
    Write(&bus, 0x7e0a44u, bank);
    Write16(&bus, 0x0000bbu, 0xdeadu);
    Write(&bus, 0x0000bdu, 0x77u);

    const Lufia2ExecutionResult result =
        Lufia2BattleRunRelativeScript(&memory, &cpu, Child, &child);
    const uint16_t expected_cursor = offset ? expected_pointer : 0xdeadu;
    const uint8_t expected_cursor_bank = offset ? bank : 0x77u;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81faf4u && child.vm_calls == expected_calls &&
        (!expected_calls || (child.vm_pointer == expected_pointer &&
                            child.vm_bank == bank)) &&
        Read16(&bus, 0x0000bbu) == expected_cursor &&
        Read(&bus, 0x0000bdu) == expected_cursor_bank &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x97u &&
        cpu.stack == 0x1ff0u && cpu.accumulator == 0xa55au &&
        cpu.x == 0x1357u && cpu.y == offset &&
        cpu.accumulator_is_8_bit == 1u && cpu.index_is_8_bit == 0u &&
        cpu.carry == 1u && cpu.overflow == 1u;
    if (!ok) {
        fprintf(stderr, "relative script base=$%04X bank=$%02X Y=$%04X result=%u/$%06X calls=%u cursor=$%04X/$%02X expected=$%04X/$%02X\n",
                base, bank, offset, result.flow, result.pc, child.vm_calls,
                Read16(&bus, 0x0000bbu), Read(&bus, 0x0000bdu),
                expected_cursor, expected_cursor_bank);
    }
    free(bus.bytes);
    return ok;
}

typedef struct EnabledActionState {
    const Lufia2Memory *memory;
    unsigned calls;
    unsigned target_record_calls;
    int order_ok;
    unsigned presentation_phase;
    unsigned presentation_sprites;
    unsigned presentation_frames;
    unsigned presentation_messages;
} EnabledActionState;

static uint8_t PresentationChild(void *context, Lufia2CpuState *cpu,
                                 uint32_t target, uint32_t site,
                                 uint8_t frame_size) {
    EnabledActionState *state = context;
    int ok = 0;
    switch (state->presentation_phase) {
    case 0u:
        ok = target == 0x81afc4u && site == 0x81b08au && frame_size == 2u;
        if (ok) state->presentation_phase = 1u;
        break;
    case 1u:
        ok = target == 0x81895eu && site == 0x81b0c8u &&
            frame_size == 3u && (uint8_t)cpu->accumulator == 0x72u;
        if (ok) state->presentation_phase = 2u;
        break;
    case 2u:
        ok = target == 0x8594e7u && site == 0x81b0d4u &&
            frame_size == 3u && cpu->x == 0xf1f0u;
        if (ok) state->presentation_phase = 3u;
        break;
    case 3u:
        ok = target == 0x8595feu && site == 0x81b0deu && frame_size == 3u;
        if (ok) {
            ++state->presentation_messages;
            state->presentation_phase = 4u;
        }
        break;
    case 4u:
        ok = target == 0x858a2fu && site == 0x81b0e5u && frame_size == 3u;
        if (ok) {
            ++state->presentation_sprites;
            state->presentation_phase = 5u;
        }
        break;
    case 5u:
        ok = target == 0x85ec81u && site == 0x81b0efu && frame_size == 3u;
        if (ok) {
            ++state->presentation_frames;
            state->presentation_phase = 4u;
        }
        break;
    default:
        break;
    }
    if (!ok) {
        state->order_ok = 0;
        return 0u;
    }
    if (frame_size == 2u) SimulateRtsFrame(state->memory, cpu);
    else SimulateRtlFrame(state->memory, cpu);
    return 1u;
}

static uint8_t EnabledActionChild(void *context, Lufia2CpuState *cpu,
                                  uint32_t target, uint32_t site,
                                  uint8_t frame_size) {
    static const uint32_t targets[] = {
        0x85cd8cu, 0x85ce21u, 0x85cd9bu, 0x8595feu, 0x81b08au
    };
    static const uint32_t sites[] = {
        0x81b075u, 0x81b079u, 0x81b07du, 0x81b081u, 0x81b085u
    };
    EnabledActionState *state = context;
    if (target == 0x81b2b5u && site == 0x81b06au && frame_size == 3u) {
        const Lufia2ExecutionResult record =
            Lufia2BattleTargetRecord(state->memory, cpu);
        if (record.flow != LUFIA2_EXECUTION_RETURNED || record.pc != 0x81b2dau) {
            state->order_ok = 0;
            return 0u;
        }
        ++state->target_record_calls;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->calls >= sizeof(targets) / sizeof(targets[0]) ||
        target != targets[state->calls] || site != sites[state->calls] ||
        frame_size != 3u) {
        state->order_ok = 0;
        return 0u;
    }
    ++state->calls;
    if (target == 0x81b08au) {
        const Lufia2ExecutionResult presentation =
            Lufia2BattleRunActionPresentation(
                state->memory, cpu, PresentationChild, state);
        if (presentation.flow != LUFIA2_EXECUTION_RETURNED ||
            presentation.pc != 0x81b0f7u) {
            state->order_ok = 0;
            return 0u;
        }
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    SimulateRtlFrame(state->memory, cpu);
    return 1u;
}

static int RunEnabledActorActionCase(uint8_t actor) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    EnabledActionState state = {.memory = &memory, .order_ok = 1};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, 0x970a5bu, 0u);
    Write(&bus, 0x7ff44eu, actor);
    Write16(&bus, 0x970a70u, 0x3000u); /* enemy index 6 target record */
    Write(&bus, 0x97300fu, 0u);
    Write(&bus, 0x971262u, 0x72u);
    Write(&bus, 0x9711ddu, 0xffu);

    const Lufia2ExecutionResult result = Lufia2BattleRunActorAction(
        &memory, &cpu, EnabledActionChild, &state);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81b089u && state.calls == 5u && state.order_ok &&
        state.target_record_calls == (actor == 0x20u ? 0u : 1u) &&
        state.presentation_phase == 4u && state.presentation_sprites == 30u &&
        state.presentation_frames == 30u && state.presentation_messages == 1u &&
        Read(&bus, 0x971266u) == 1u &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x97u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal && cpu.direct_page == 0u;
    if (!ok)
        fprintf(stderr, "enabled actor action flow=%u/$%06X calls=%u order=%d phase=%u sprites=%u frames=%u messages=%u count=%u stack=$%04X bank=$%02X/$%02X width=%u/%u\n",
                result.flow, result.pc, state.calls, state.order_ok,
                state.presentation_phase, state.presentation_sprites,
                state.presentation_frames, state.presentation_messages,
                Read(&bus, 0x971266u), cpu.stack, cpu.program_bank,
                cpu.data_bank, cpu.accumulator_is_8_bit, cpu.index_is_8_bit);
    free(bus.bytes);
    return ok;
}

typedef struct ActorStatusSkipState {
    const Lufia2Memory *memory;
    unsigned target_record_calls;
    unsigned service_calls;
    int service_order_ok;
} ActorStatusSkipState;

static uint8_t ActorStatusSkipChild(void *context, Lufia2CpuState *cpu,
                                    uint32_t target, uint32_t site,
                                    uint8_t frame_size) {
    ActorStatusSkipState *state = context;
    if (target != 0x81b2b5u || site != 0x81b06au || frame_size != 3u)
        goto services;
    ++state->target_record_calls;
    const Lufia2ExecutionResult record =
        Lufia2BattleTargetRecord(state->memory, cpu);
    if (record.flow != LUFIA2_EXECUTION_RETURNED || record.pc != 0x81b2dau)
        return 0u;
    SimulateRtlFrame(state->memory, cpu);
    return 1u;
services: {
    static const uint32_t targets[] = {
        0x85cd8cu, 0x85ce21u, 0x85cd9bu, 0x8595feu, 0x81b08au
    };
    static const uint32_t sites[] = {
        0x81b075u, 0x81b079u, 0x81b07du, 0x81b081u, 0x81b085u
    };
    if (frame_size != 3u || state->service_calls >= 5u ||
        target != targets[state->service_calls] ||
        site != sites[state->service_calls]) {
        state->service_order_ok = 0;
        return 0u;
    }
    ++state->service_calls;
    SimulateRtlFrame(state->memory, cpu);
    return 1u;
}
}

static int RunActorStatusMaskSweep(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Write(&bus, 0x970a5bu, 0u);
    Write(&bus, 0x7ff44eu, 0x82u);
    Write16(&bus, 0x970a70u, 0x3000u); /* enemy index 6 target record */
    unsigned passed = 0u;
    for (unsigned status = 0u; status < 256u; ++status) {
        Lufia2CpuState cpu = {0};
        ActorStatusSkipState state = {
            .memory = &memory, .service_order_ok = 1
        };
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0x97u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        Write(&bus, 0x97300fu, (uint8_t)status);
        const Lufia2ExecutionResult result = Lufia2BattleRunActorAction(
            &memory, &cpu, ActorStatusSkipChild, &state);
        const int skipped = (status & 0x2cu) != 0u;
        const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
            result.pc == 0x81b089u && state.target_record_calls == 1u &&
            state.service_calls == (skipped ? 0u : 5u) && state.service_order_ok &&
            cpu.stack == 0x1ff0u && cpu.program_bank == 0x81u &&
            cpu.data_bank == 0x97u && cpu.accumulator_is_8_bit &&
            !cpu.index_is_8_bit && !cpu.decimal && cpu.direct_page == 0u;
        if (!ok) {
            fprintf(stderr, "actor status=$%02X flow=%u/$%06X record=%u services=%u skipped=%d stack=$%04X\n",
                    status, result.flow, result.pc, state.target_record_calls,
                    state.service_calls, skipped, cpu.stack);
            free(bus.bytes);
            return 0;
        }
        ++passed;
    }
    free(bus.bytes);
    return passed == 256u;
}

static int RunActorAlternateSweep(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Write(&bus, 0x970a5bu, 0u);
    Write(&bus, 0x7ff44eu, 0x82u);
    Write(&bus, 0x97300fu, 0x20u);
    Write16(&bus, 0x970a70u, 0x3000u);
    unsigned passed = 0u;
    for (unsigned alternate = 0u; alternate < 256u; ++alternate) {
        Lufia2CpuState cpu = {0};
        ActorStatusSkipState state = {
            .memory = &memory, .service_order_ok = 1
        };
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0x97u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        Write(&bus, 0x7ffab6u, (uint8_t)alternate);
        const Lufia2ExecutionResult result = Lufia2BattleRunActorAction(
            &memory, &cpu, ActorStatusSkipChild, &state);
        const int ordinary = alternate == 0u;
        const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
            result.pc == 0x81b089u &&
            state.target_record_calls == (ordinary ? 1u : 0u) &&
            state.service_calls == (ordinary ? 0u : 5u) &&
            state.service_order_ok && cpu.stack == 0x1ff0u &&
            cpu.program_bank == 0x81u && cpu.data_bank == 0x97u &&
            cpu.accumulator_is_8_bit && !cpu.index_is_8_bit &&
            !cpu.decimal && cpu.direct_page == 0u;
        if (!ok) {
            fprintf(stderr, "actor alternate=$%02X flow=%u/$%06X record=%u services=%u stack=$%04X\n",
                    alternate, result.flow, result.pc, state.target_record_calls,
                    state.service_calls, cpu.stack);
            free(bus.bytes);
            return 0;
        }
        ++passed;
    }
    free(bus.bytes);
    return passed == 256u;
}

typedef struct UnexpectedActorChildState {
    unsigned calls;
} UnexpectedActorChildState;

static uint8_t UnexpectedActorChild(void *context, Lufia2CpuState *cpu,
                                    uint32_t target, uint32_t site,
                                    uint8_t frame_size) {
    UnexpectedActorChildState *state = context;
    (void)cpu;
    (void)target;
    (void)site;
    (void)frame_size;
    ++state->calls;
    return 0u;
}

static int RunActorDisabledSweep(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (unsigned disabled = 1u; disabled < 256u; ++disabled) {
        Lufia2CpuState cpu = {0};
        UnexpectedActorChildState state = {0u};
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0x97u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        Write(&bus, 0x970a5bu, (uint8_t)disabled);
        const Lufia2ExecutionResult result = Lufia2BattleRunActorAction(
            &memory, &cpu, UnexpectedActorChild, &state);
        const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
            result.pc == 0x81b089u && state.calls == 0u &&
            cpu.stack == 0x1ff0u && cpu.program_bank == 0x81u &&
            cpu.data_bank == 0x97u && cpu.accumulator_is_8_bit &&
            !cpu.index_is_8_bit && !cpu.decimal && cpu.direct_page == 0u;
        if (!ok) {
            fprintf(stderr, "actor disabled=$%02X flow=%u/$%06X children=%u stack=$%04X\n",
                    disabled, result.flow, result.pc, state.calls, cpu.stack);
            free(bus.bytes);
            return 0;
        }
        ++passed;
    }
    free(bus.bytes);
    return passed == 255u;
}

typedef struct OrdinaryPresentationState {
    const Lufia2Memory *memory;
    unsigned phase;
    unsigned effect_calls;
    unsigned popup_calls;
    uint8_t effect_values[3];
    int carry_clear;
} OrdinaryPresentationState;

static uint8_t OrdinaryPresentationChild(void *context, Lufia2CpuState *cpu,
                                        uint32_t target, uint32_t site,
                                        uint8_t frame_size) {
    OrdinaryPresentationState *state = context;
    if (target == 0x81afc4u && site == 0x81b08au && frame_size == 2u &&
        state->phase == 0u) {
        state->phase = 1u;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x81b139u && site == 0x81b094u && frame_size == 3u &&
        state->phase == 1u) {
        const Lufia2ExecutionResult effects = Lufia2BattleRunActionEffects(
            state->memory, cpu, OrdinaryPresentationChild, state);
        if (effects.flow != LUFIA2_EXECUTION_RETURNED || effects.pc != 0x81b173u)
            return 0u;
        state->phase = 2u;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x81c35fu && frame_size == 3u && state->phase == 1u &&
        ((site == 0x81b13bu && cpu->accumulator == 1u) ||
         (site == 0x81b14du && cpu->accumulator == 3u))) {
        ++state->popup_calls;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (target == 0x81895eu && frame_size == 3u && state->phase == 1u &&
        site == 0x81b158u && state->effect_calls < 3u) {
        state->effect_values[state->effect_calls++] = (uint8_t)cpu->accumulator;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 2u && target == 0x81895eu && site == 0x81b0a6u &&
        frame_size == 3u && (uint8_t)cpu->accumulator == 0xdeu) {
        state->phase = 3u;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 3u && target == 0x858a39u && site == 0x81b0adu &&
        frame_size == 3u) {
        state->phase = 4u;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 4u && target == 0x85ec81u && site == 0x81b0b7u &&
        frame_size == 3u) {
        state->phase = 5u;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 5u && target == 0x8593b7u && site == 0x81b0bbu &&
        frame_size == 3u) {
        state->carry_clear = 1;
        cpu->carry = false;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    return 0u;
}

static int RunOrdinaryActionPresentationCase(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    OrdinaryPresentationState state = {.memory = &memory};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, 0x971262u, 0x31u);
    Write(&bus, 0x7ffab6u, 1u); /* select alternate follow-up branch */
    const Lufia2ExecutionResult result = Lufia2BattleRunActionPresentation(
        &memory, &cpu, OrdinaryPresentationChild, &state);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x81b0c1u && state.phase == 5u && state.popup_calls == 2u &&
        state.effect_calls == 1u && state.effect_values[0] == 0x31u &&
        state.carry_clear && cpu.stack == 0x1ff0u && cpu.program_bank == 0x81u &&
        cpu.data_bank == 0x97u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal && cpu.direct_page == 0u;
    if (!ok)
        fprintf(stderr, "ordinary action presentation flow=%u/$%06X phase=%u popup=%u effects=%u/$%02X carry=%d stack=$%04X\n",
                result.flow, result.pc, state.phase, state.popup_calls,
                state.effect_calls, state.effect_values[0], state.carry_clear,
                cpu.stack);
    free(bus.bytes);
    return ok;
}

typedef struct FinishPresentationState {
    const Lufia2Memory *memory;
    unsigned phase;
    unsigned effect_phase;
    unsigned finish_phase;
    unsigned popup_calls;
    unsigned effect_calls;
    unsigned finish_sprites;
    unsigned finish_frames;
    int carry_clear;
    uint8_t followup_carry;
    uint8_t effect_values[3];
} FinishPresentationState;

static uint8_t FinishPresentationChild(void *context, Lufia2CpuState *cpu,
                                       uint32_t target, uint32_t site,
                                       uint8_t frame_size) {
    FinishPresentationState *state = context;
    if (state->phase == 0u && target == 0x81afc4u &&
        site == 0x81b08au && frame_size == 2u) {
        state->phase = 1u;
        SimulateRtsFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 1u && target == 0x81b139u &&
        site == 0x81b094u && frame_size == 3u) {
        const Lufia2ExecutionResult effects = Lufia2BattleRunActionEffects(
            state->memory, cpu, FinishPresentationChild, state);
        if (effects.flow != LUFIA2_EXECUTION_RETURNED || effects.pc != 0x81b173u)
            return 0u;
        state->phase = 2u;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 1u && target == 0x81c35fu && frame_size == 3u &&
        ((site == 0x81b13bu && cpu->accumulator == 1u) ||
         (site == 0x81b14du && cpu->accumulator == 3u))) {
        ++state->popup_calls;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 1u && target == 0x81895eu &&
        site == 0x81b147u && frame_size == 3u &&
        (uint8_t)cpu->accumulator == 0x9au && state->effect_calls < 3u) {
        state->effect_values[state->effect_calls++] = (uint8_t)cpu->accumulator;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 1u && target == 0x81895eu &&
        site == 0x81b158u && frame_size == 3u && state->effect_calls < 3u) {
        state->effect_values[state->effect_calls++] = (uint8_t)cpu->accumulator;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 2u && target == 0x81b174u &&
        site == 0x81b09eu && frame_size == 3u) {
        const Lufia2ExecutionResult finish = Lufia2BattleFinishActionEffects(
            state->memory, cpu, FinishPresentationChild, state);
        if (finish.flow != LUFIA2_EXECUTION_RETURNED || finish.pc != 0x81b1a2u)
            return 0u;
        state->phase = 3u;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 2u && target == 0x81895eu &&
        site == 0x81b182u && frame_size == 3u &&
        (uint8_t)cpu->accumulator == 0xdcu && state->effect_calls < 3u) {
        state->effect_values[state->effect_calls++] = (uint8_t)cpu->accumulator;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 2u && frame_size == 3u) {
        static const uint32_t targets[] = {
            0x81c35fu, 0x85948cu, 0x81bae8u, 0x859dd4u,
            0x85ec81u, 0x859bdau, 0x85ec81u
        };
        static const uint32_t sites[] = {
            0x81b176u, 0x81b186u, 0x81b18au, 0x81b18eu,
            0x81b192u, 0x81b198u, 0x81b19eu
        };
        if (state->finish_phase >= 7u || target != targets[state->finish_phase] ||
            site != sites[state->finish_phase]) return 0u;
        if (state->finish_phase == 5u) {
            if (cpu->accumulator_is_8_bit) return 0u;
            ++state->finish_sprites;
        } else {
            if (!cpu->accumulator_is_8_bit) return 0u;
            if (state->finish_phase == 0u && cpu->accumulator != 0u) return 0u;
            if (state->finish_phase == 4u) ++state->finish_frames;
            if (state->finish_phase == 6u) ++state->finish_frames;
        }
        ++state->finish_phase;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 3u && target == 0x858a39u &&
        site == 0x81b0adu && frame_size == 3u) {
        state->phase = 4u;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 4u && target == 0x85ec81u &&
        site == 0x81b0b7u && frame_size == 3u) {
        state->phase = 5u;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    if (state->phase == 5u && target == 0x8593b7u &&
        site == 0x81b0bbu && frame_size == 3u) {
        state->carry_clear = state->followup_carry == 0u;
        cpu->carry = state->followup_carry != 0u;
        state->phase = 6u;
        SimulateRtlFrame(state->memory, cpu);
        return 1u;
    }
    return 0u;
}

static int RunFinishActionPresentationCase(uint8_t target_count,
                                           uint8_t followup_carry) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    FinishPresentationState state = {
        .memory = &memory, .followup_carry = followup_carry
    };
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, 0x971262u, 0x31u);
    Write(&bus, 0x7ffab6u, 0u);
    Write(&bus, 0x7e4f0au, target_count);
    const Lufia2ExecutionResult result = Lufia2BattleRunActionPresentation(
        &memory, &cpu, FinishPresentationChild, &state);
    const int ok = result.flow == (followup_carry ? LUFIA2_EXECUTION_BOUNDARY :
                                                    LUFIA2_EXECUTION_RETURNED) &&
        result.pc == (followup_carry ? 0x8188d5u : 0x81b0c1u) &&
        state.phase == 6u && state.popup_calls == 2u &&
        state.effect_calls == (target_count ? 3u : 1u) &&
        (target_count ? state.effect_values[0] == 0x9au :
                        state.effect_values[0] == 0x31u) &&
        (!target_count || (state.effect_values[1] == 0x31u &&
                           state.effect_values[2] == 0xdcu)) &&
        state.finish_phase == 7u && state.finish_sprites == 1u &&
        state.finish_frames == 2u &&
        state.carry_clear == (followup_carry == 0u) &&
        Read(&bus, 0x971266u) == 0u && Read(&bus, 0x7ff8a2u) == 0u &&
        Read(&bus, 0x970b5du) == 0u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x97u &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit &&
        !cpu.decimal && cpu.direct_page == 0u;
    if (!ok)
        fprintf(stderr, "finish action presentation targets=%u flow=%u/$%06X phase=%u finish=%u popup=%u effect=%u/$%02X/$%02X/$%02X stack=$%04X\n",
                target_count,
                result.flow, result.pc, state.phase, state.finish_phase,
                state.popup_calls, state.effect_calls, state.effect_values[0],
                state.effect_values[1], state.effect_values[2], cpu.stack);
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)RunCase(0x4567u, 0xeb27u, 0x96u, 1u, 0u);
    checks += (unsigned)RunCase(0u, 0xef20u, 0x85u, 0u, 0u);
    checks += (unsigned)RunCase(0x4567u, 0xeb27u, 0x96u, 1u, 1u);
    checks += (unsigned)RunPreparedActionCase(0u);
    checks += (unsigned)RunPreparedActionCase(0x20u);
    checks += (unsigned)RunTurnExecutorCase(0u);
    checks += (unsigned)RunTurnExecutorCase(1u);
    checks += (unsigned)RunConfiguredCase(0x0102u, 0xa000u, 0x96u,
                                          0xa102u, 0x96u);
    checks += (unsigned)RunConfiguredCase(0u, 0xa000u, 0x96u,
                                          0xef20u, 0x85u);
    checks += (unsigned)RunRelativeScriptCase(0x4567u, 0x96u, 2u,
                                              0x4569u, 1u);
    checks += (unsigned)RunRelativeScriptCase(0xfffeu, 0x96u, 3u,
                                              0x0001u, 1u);
    checks += (unsigned)RunRelativeScriptCase(0xa000u, 0x96u, 0u,
                                              0xa000u, 0u);
    checks += (unsigned)RunEnabledActorActionCase(0x20u);
    checks += (unsigned)RunEnabledActorActionCase(0x82u);
    checks += (unsigned)RunActorStatusMaskSweep();
    checks += (unsigned)RunActorAlternateSweep();
    checks += (unsigned)RunActorDisabledSweep();
    checks += (unsigned)RunOrdinaryActionPresentationCase();
    checks += (unsigned)RunFinishActionPresentationCase(0u, 0u);
    checks += (unsigned)RunFinishActionPresentationCase(1u, 0u);
    checks += (unsigned)RunFinishActionPresentationCase(1u, 1u);
    if (checks != 21u) {
        fprintf(stderr, "battle script route cases: %u/21 passed\n", checks);
        return 1;
    }
    printf("battle script route checks: %u passed, including status, alternate, and disabled-byte sweeps\n", checks);
    return 0;
}
