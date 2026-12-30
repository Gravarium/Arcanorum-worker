#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1u << 24,
    ACTION_MESSAGE_ID = 0x0a11u,
    RESOURCE_TABLE = 0x978000u,
    MESSAGE_BUFFER = 0x7ff000u,
    STACK_TOP = 0x1ff0u
};

typedef struct SyntheticBus {
    uint8_t *bytes;
} SyntheticBus;

static uint32_t Physical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (offset < 0x2000u &&
        (bank < 0x40u || (bank >= 0x80u && bank < 0xc0u)))
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t ReadByte(void *context, uint32_t address) {
    SyntheticBus *bus = context;
    return bus->bytes[Physical(address)];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    SyntheticBus *bus = context;
    bus->bytes[Physical(address)] = value;
}

static void Write16(SyntheticBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[Physical(address)] = (uint8_t)value;
    bus->bytes[Physical(address + 1u)] = (uint8_t)(value >> 8);
}

static int RunMessage(SyntheticBus *bus, Lufia2Memory *memory,
                      uint16_t message_id, uint16_t table_index,
                      uint16_t resource_offset, const uint8_t *resource,
                      size_t resource_size,
                      const uint8_t *expected, size_t expected_size) {
    Lufia2CpuState cpu = {0};
    const uint16_t original_a = 0x1357u;
    const uint16_t original_x = 0x2468u;
    const uint16_t original_y = 0x369au;
    const uint16_t stack = STACK_TOP;
    const uint32_t table_entry = RESOURCE_TABLE + (uint32_t)table_index * 2u;

    Write16(bus, 0x850000u | ACTION_MESSAGE_ID, message_id);
    Write16(bus, table_entry, resource_offset);
    for (size_t i = 0; i < expected_size + 2u; ++i)
        bus->bytes[MESSAGE_BUFFER + i] = 0xcdu;
    for (size_t i = 0; i < resource_size; ++i) {
        bus->bytes[RESOURCE_TABLE + resource_offset + i] = resource[i];
    }

    cpu.accumulator = original_a;
    cpu.x = original_x;
    cpu.y = original_y;
    cpu.stack = stack;
    cpu.data_bank = 0x7eu;
    cpu.program_bank = 0x85u;
    cpu.carry = 1u;
    cpu.overflow = 1u;
    cpu.irq_disable = 1u;

    const Lufia2ExecutionResult result =
        Lufia2BattleExpandActionMessage(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85c5b4u ||
        cpu.stack != stack || cpu.data_bank != 0x7eu ||
        cpu.accumulator != original_a || cpu.x != original_x || cpu.y != original_y ||
        !cpu.carry || !cpu.overflow || !cpu.irq_disable ||
        cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
        fprintf(stderr, "FAIL message id=$%04X return/context mismatch\n", message_id);
        return 0;
    }
    for (size_t i = 0; i < expected_size; ++i) {
        if (bus->bytes[MESSAGE_BUFFER + i] != expected[i]) {
            fprintf(stderr, "FAIL message id=$%04X output offset=%zu\n",
                    message_id, i);
            return 0;
        }
    }
    if (bus->bytes[MESSAGE_BUFFER + expected_size] != 0u ||
        bus->bytes[MESSAGE_BUFFER + expected_size + 1u] != 0xcdu) {
        fprintf(stderr, "FAIL message id=$%04X terminator/overrun\n", message_id);
        return 0;
    }
    return 1;
}

int main(void) {
    SyntheticBus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 2;
    Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    static const uint8_t literal_resource[] = {'A', 0x0au, 'B', 0u};
    static const uint8_t literal_expected[] = {'A', 0x0au, 'B'};
    static const uint8_t remapped_resource[] = {'C', 0u};
    static const uint8_t remapped_expected[] = {'C'};

    const int literal_ok = RunMessage(&bus, &memory, 0u, 0u, 0x0100u,
                                      literal_resource, sizeof(literal_resource),
                                      literal_expected,
                                      sizeof(literal_expected));
    /* $0300 maps to table index $0230 * 2 = $0460 in source arithmetic. */
    const int remapped_ok = RunMessage(&bus, &memory, 0x0300u, 0x0230u,
                                       0x0200u, remapped_resource,
                                       sizeof(remapped_resource),
                                       remapped_expected,
                                       sizeof(remapped_expected));

    free(bus.bytes);
    if (!literal_ok || !remapped_ok)
        return 1;
    puts("battle action-message parser checks: 2 passed (synthetic literals/remap)");
    return 0;
}
