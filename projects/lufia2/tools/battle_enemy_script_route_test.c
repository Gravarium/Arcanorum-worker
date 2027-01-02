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
                            uint8_t vm_bank; uint8_t execute_vm; } ChildState;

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

int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)RunCase(0x4567u, 0xeb27u, 0x96u, 1u, 0u);
    checks += (unsigned)RunCase(0u, 0xef20u, 0x85u, 0u, 0u);
    checks += (unsigned)RunCase(0x4567u, 0xeb27u, 0x96u, 1u, 1u);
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
    if (checks != 8u) {
        fprintf(stderr, "battle script route cases: %u/8 passed\n", checks);
        return 1;
    }
    printf("battle script route checks: %u passed, including enemy route into actual VM opcode $28 and END\n", checks);
    return 0;
}
