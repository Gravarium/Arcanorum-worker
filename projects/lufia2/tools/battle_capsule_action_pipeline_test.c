#include "core/child_call.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ACTION_RECORD = 0x7ff44eu,
    ACTION_PARAMETER = ACTION_RECORD + 8u,
    MESSAGE_NAME_POINTER = 0x7e0a42u,
    MESSAGE_NAME_BANK = 0x7e0a44u,
    MESSAGE_COUNT = 0x7e1266u,
    MESSAGE_BUFFER = 0x7e1269u,
    ACTION_EFFECT = 0x7e1262u,
    ACTION_DISABLED = 0x7e0a5bu,
    CAPSULE_OFFSETS = 0x97f63bu,
    MESSAGE_POINTERS = 0xa5df00u,
    MESSAGE_TEXT = 0xa5e000u,
    CAPSULE_MARKER = 0x10u,
    TEST_PARAMETER = 0u,
    TEST_MESSAGE = 5u
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    unsigned vm_calls;
    unsigned action_calls;
    uint16_t vm_pointer;
    uint8_t vm_bank;
    uint8_t indexed_message;
    uint16_t effect_word;
} ChildState;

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

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
        ((uint16_t)Read(bus, address + 1u) << 8));
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (frame_size != 3u) return 0u;

    if (target == 0x81f476u) {
        const Lufia2ExecutionResult result =
            Lufia2CapsuleActionRecordPointer(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81f480u)
            return 0u;
    } else if (target == 0x8595c6u) {
        state->indexed_message = (uint8_t)cpu->accumulator;
        const Lufia2ExecutionResult result =
            Lufia2BattleLoadIndexedMessage(state->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x8595fdu)
            return 0u;
    } else if (target == 0x81fac9u) {
        const Lufia2ExecutionResult result = Lufia2BattleRunRelativeScript(
            state->memory, cpu, Child, state);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81faf4u)
            return 0u;
    } else if (target == 0x85b452u) {
        ++state->vm_calls;
        state->vm_pointer = Read16((Bus *)state->memory->context, 0x00bbu);
        state->vm_bank = Read(state->memory->context, 0x00bdu);
    } else if (target == 0x81b057u) {
        ++state->action_calls;
        const Lufia2ExecutionResult result = Lufia2BattleRunActorAction(
            state->memory, cpu, Child, state);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x81b089u)
            return 0u;
    } else {
        return 0u;
    }

    SimulateRtlFrame(state->memory, cpu);
    ++state->calls;
    return 1u;
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t high_byte, uint8_t expected_effect) {
    const uint16_t action_record_offset = 0x0100u;
    const uint16_t action_record_pointer = (uint16_t)(0xf63bu + action_record_offset);
    const uint16_t lookup_word = (uint16_t)(((uint16_t)high_byte << 8) | TEST_MESSAGE);
    const uint16_t message_pointer = 0x0100u;
    const uint8_t message[] = {'C', 'a', 'p', 's', 'u', 'l', 'e', 0u};

    Write(bus, ACTION_RECORD, CAPSULE_MARKER);
    Write16(bus, ACTION_PARAMETER, TEST_PARAMETER);
    Write16(bus, CAPSULE_OFFSETS, action_record_offset);
    Write16(bus, 0x970000u + action_record_pointer, lookup_word);
    Write16(bus, MESSAGE_POINTERS + TEST_MESSAGE * 2u, message_pointer);
    for (unsigned byte = 0; byte < sizeof(message); ++byte)
        Write(bus, MESSAGE_TEXT + byte, message[byte]);
    for (unsigned byte = 0; byte < sizeof(message); ++byte)
        Write(bus, MESSAGE_BUFFER + byte, 0xeeu);
    Write(bus, MESSAGE_COUNT, 0xeeu);
    Write(bus, ACTION_EFFECT, 0xeeu);
    /* Synthetic disabled flag takes the source-confirmed early return in B057. */
    Write(bus, ACTION_DISABLED, 1u);
    Write16(bus, MESSAGE_NAME_POINTER, 0u);
    Write(bus, MESSAGE_NAME_BANK, 0u);

    ChildState child = {memory, 0u, 0u, 0u, 0u, 0u, 0u, lookup_word};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    const Lufia2ExecutionResult result =
        Lufia2BattleCapsuleAction(memory, &cpu, Child, &child);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x81ad8bu &&
        child.calls == 5u && child.vm_calls == 1u && child.action_calls == 1u &&
        child.indexed_message == TEST_MESSAGE &&
        child.vm_pointer == (uint16_t)(action_record_pointer + 2u) &&
        child.vm_bank == 0x97u && Read16(bus, MESSAGE_NAME_POINTER) == action_record_pointer &&
        Read(bus, MESSAGE_NAME_BANK) == 0x97u &&
        Read(bus, MESSAGE_COUNT) == 1u && Read(bus, ACTION_EFFECT) == expected_effect &&
        cpu.program_bank == 0x81u && cpu.data_bank == 0x97u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit == 1u &&
        cpu.index_is_8_bit == 0u && cpu.direct_page == 0u;
    for (unsigned byte = 0; byte < sizeof(message); ++byte)
        ok = ok && Read(bus, MESSAGE_BUFFER + byte) == message[byte];
    if (!ok) {
        fprintf(stderr, "FAIL high=$%02X effect=$%02X result=%u/$%06X calls=%u VM=%u/$%04X/$%02X indexed=%u pointer=$%04X bank=$%02X stack=$%04X\n",
                high_byte, Read(bus, ACTION_EFFECT), result.flow, result.pc,
                child.calls, child.vm_calls, child.vm_pointer, child.vm_bank,
                child.indexed_message, Read16(bus, MESSAGE_NAME_POINTER),
                Read(bus, MESSAGE_NAME_BANK), cpu.stack);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};

    const uint8_t high_bytes[] = {0u, 1u, 0x72u, 0xf0u};
    const uint8_t expected_effects[] = {0xffu, 1u, 0x72u, 0xf0u};
    unsigned passed = 0u;
    for (unsigned index = 0; index < sizeof(high_bytes); ++index)
        passed += (unsigned)RunCase(&bus, &memory, high_bytes[index],
                                    expected_effects[index]);

    free(bus.bytes);
    if (passed != sizeof(high_bytes)) {
        fprintf(stderr, "capsule action pipeline checks: %u/%zu passed\n",
                passed, sizeof(high_bytes));
        return 1;
    }
    printf("capsule action pipeline checks: %u passed\n", passed);
    return 0;
}
