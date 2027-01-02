#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    ACTION_MESSAGE_ID = 0x0a11u,
    RESOURCE_TABLE = 0x978000u,
    SHORT_DICTIONARY = 0x9eddccu,
    LONG_DICTIONARY = 0x8eea00u,
    FORMAT_INPUT = 0x7fe000u,
    MESSAGE_BUFFER = 0x7ff000u,
    STACK_TOP = 0x1ff0u
};

typedef struct SyntheticBus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint8_t multiply_b;
    uint16_t multiply_result;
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
    if (address == 0x004216u)
        return (uint8_t)bus->multiply_result;
    if (address == 0x004217u)
        return (uint8_t)(bus->multiply_result >> 8);
    return bus->bytes[Physical(address)];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    SyntheticBus *bus = context;
    if (address == 0x004202u) {
        bus->multiply_a = value;
        return;
    }
    if (address == 0x004203u) {
        bus->multiply_b = value;
        bus->multiply_result = (uint16_t)bus->multiply_a * bus->multiply_b;
        return;
    }
    bus->bytes[Physical(address)] = value;
}

static void Write16(SyntheticBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[Physical(address)] = (uint8_t)value;
    bus->bytes[Physical(address + 1u)] = (uint8_t)(value >> 8);
}

static void PushFixtureByte(SyntheticBus *bus, uint16_t *stack, uint8_t value) {
    bus->bytes[Physical(*stack)] = value;
    *stack = (uint16_t)(*stack - 1u);
}

static void PushFixtureWord(SyntheticBus *bus, uint16_t *stack, uint16_t value) {
    PushFixtureByte(bus, stack, (uint8_t)(value >> 8));
    PushFixtureByte(bus, stack, (uint8_t)value);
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

static int RunFormatter(SyntheticBus *bus, Lufia2Memory *memory,
                        const uint8_t *input, size_t input_size,
                        const uint8_t *expected, size_t expected_size) {
    Lufia2CpuState cpu = {0};
    const uint16_t original_a = 0x1357u;
    const uint16_t original_x = 0x2468u;
    const uint16_t original_y = 0x369au;
    uint16_t stack = STACK_TOP;
    const uint8_t original_status = 0x25u; /* M=1, I=1, C=1; X=0. */

    for (size_t i = 0; i < 40u; ++i)
        bus->bytes[MESSAGE_BUFFER + i] = 0xcdu;
    for (size_t i = 0; i < input_size; ++i)
        bus->bytes[FORMAT_INPUT + i] = input[i];
    bus->bytes[0x7f0000u | 0x09f2u] = 0u;

    PushFixtureByte(bus, &stack, original_status);
    PushFixtureByte(bus, &stack, 0x7eu);
    PushFixtureWord(bus, &stack, original_a);
    PushFixtureWord(bus, &stack, original_x);
    PushFixtureWord(bus, &stack, original_y);

    cpu.stack = stack;
    cpu.data_bank = 0x7fu;
    cpu.program_bank = 0x85u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.y = 0xe000u;

    const Lufia2ExecutionResult result =
        Lufia2BattleFormatResourceMessage(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85c60du ||
        cpu.stack != STACK_TOP || cpu.data_bank != 0x7eu ||
        cpu.accumulator != original_a || cpu.x != original_x || cpu.y != original_y ||
        !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || !cpu.carry ||
        !cpu.irq_disable || ReadByte(bus, 0x7f09f2u) != 36u) {
        fprintf(stderr, "FAIL formatter return/context mismatch\n");
        return 0;
    }
    for (size_t i = 0; i < expected_size; ++i) {
        if (bus->bytes[MESSAGE_BUFFER + i] != expected[i]) {
            fprintf(stderr, "FAIL formatter output offset=%zu expected=%02X actual=%02X\n",
                    i, expected[i], bus->bytes[MESSAGE_BUFFER + i]);
            return 0;
        }
    }
    if (bus->bytes[MESSAGE_BUFFER + expected_size] != 0u ||
        bus->bytes[MESSAGE_BUFFER + expected_size + 1u] != 0xcdu) {
        fprintf(stderr, "FAIL formatter terminator/overrun (%02X %02X)\n",
                bus->bytes[MESSAGE_BUFFER + expected_size],
                bus->bytes[MESSAGE_BUFFER + expected_size + 1u]);
        return 0;
    }
    return 1;
}

int main(void) {
    SyntheticBus bus = {calloc(BUS_SIZE, 1u), 0u, 0u, 0u};
    if (!bus.bytes)
        return 2;
    Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    static const uint8_t literal_resource[] = {'A', 0x0au, 'B', 0u};
    static const uint8_t literal_expected[] = {'A', 0x0au, 'B'};
    static const uint8_t remapped_resource[] = {'C', 0u};
    static const uint8_t remapped_expected[] = {'C'};
    static const uint8_t short_resource[] = {0x81u, 0u};
    static const uint8_t short_expected[] = {'H'};
    static const uint8_t short_arg_resource[] = {0x05u, 0u, 0u};
    static const uint8_t short_arg_expected[] = {'D'};
    static const uint8_t short_product_resource[] = {0x06u, 0u, 0u};
    static const uint8_t short_product_expected[] = {'M'};
    static const uint8_t long_resource[] = {0x10u, 0u, 0u};
    static const uint8_t long_expected[] = {'L'};
    static const uint8_t long_product_resource[] = {0x11u, 0u, 0u};
    static const uint8_t long_product_expected[] = {'N'};
    static const uint8_t single_line_input[] = {'A', 0u};
    static const uint8_t newline_input[] = {'A', 0x0au, 'B', 0u};
    static const uint8_t control_input[] = {0x01u, 0x55u, 'B', 0u};
    uint8_t single_line_expected[36];
    uint8_t newline_expected[36];
    uint8_t control_expected[37];

    memset(single_line_expected, 0x10, sizeof(single_line_expected));
    single_line_expected[0] = 'A';
    memset(newline_expected, 0x10, sizeof(newline_expected));
    newline_expected[0] = 'A';
    newline_expected[18] = 'B';
    memset(control_expected, 0x10, sizeof(control_expected));
    control_expected[0] = 0x01u;
    control_expected[1] = 0x55u;
    control_expected[2] = 'B';

    /* Synthetic dictionary entries are offsets followed by NUL strings. */
    Write16(&bus, SHORT_DICTIONARY + 0x0002u, 0x0300u);
    bus.bytes[SHORT_DICTIONARY + 0x0300u] = 'H';
    bus.bytes[SHORT_DICTIONARY + 0x0301u] = 0u;
    Write16(&bus, SHORT_DICTIONARY + 0x0100u, 0x0200u);
    bus.bytes[SHORT_DICTIONARY + 0x0200u] = 'D';
    bus.bytes[SHORT_DICTIONARY + 0x0201u] = 0u;
    Write16(&bus, SHORT_DICTIONARY + 0x02feu, 0x0400u);
    bus.bytes[SHORT_DICTIONARY + 0x0400u] = 'M';
    bus.bytes[SHORT_DICTIONARY + 0x0401u] = 0u;
    Write16(&bus, LONG_DICTIONARY, 0x0100u);
    bus.bytes[LONG_DICTIONARY + 0x0100u] = 'L';
    bus.bytes[LONG_DICTIONARY + 0x0101u] = 0u;
    Write16(&bus, LONG_DICTIONARY + 0x01feu, 0x0300u);
    bus.bytes[LONG_DICTIONARY + 0x0300u] = 'N';
    bus.bytes[LONG_DICTIONARY + 0x0301u] = 0u;

    const int literal_ok = RunMessage(&bus, &memory, 0u, 0u, 0x0100u,
                                      literal_resource, sizeof(literal_resource),
                                      literal_expected,
                                      sizeof(literal_expected));
    const int short_ok = RunMessage(&bus, &memory, 1u, 1u, 0x0200u,
                                    short_resource, sizeof(short_resource),
                                    short_expected, sizeof(short_expected));
    const int short_arg_ok = RunMessage(&bus, &memory, 2u, 2u, 0x0300u,
                                        short_arg_resource,
                                        sizeof(short_arg_resource),
                                        short_arg_expected,
                                        sizeof(short_arg_expected));
    const int short_product_ok = RunMessage(&bus, &memory, 4u, 4u, 0x0500u,
                                            short_product_resource,
                                            sizeof(short_product_resource),
                                            short_product_expected,
                                            sizeof(short_product_expected));
    const int long_ok = RunMessage(&bus, &memory, 3u, 3u, 0x0400u,
                                   long_resource, sizeof(long_resource),
                                   long_expected, sizeof(long_expected));
    const int long_product_ok = RunMessage(&bus, &memory, 5u, 5u, 0x0600u,
                                           long_product_resource,
                                           sizeof(long_product_resource),
                                           long_product_expected,
                                           sizeof(long_product_expected));
    /* $0300 maps to table index $0230 * 2 = $0460 in source arithmetic. */
    const int remapped_ok = RunMessage(&bus, &memory, 0x0300u, 0x0230u,
                                       0x0500u, remapped_resource,
                                       sizeof(remapped_resource),
                                       remapped_expected,
                                       sizeof(remapped_expected));
    const int single_line_format_ok = RunFormatter(
        &bus, &memory, single_line_input, sizeof(single_line_input),
        single_line_expected, sizeof(single_line_expected));
    const int newline_format_ok = RunFormatter(
        &bus, &memory, newline_input, sizeof(newline_input),
        newline_expected, sizeof(newline_expected));
    const int control_format_ok = RunFormatter(
        &bus, &memory, control_input, sizeof(control_input),
        control_expected, sizeof(control_expected));

    free(bus.bytes);
    if (!literal_ok || !short_ok || !short_arg_ok || !short_product_ok ||
        !long_ok || !long_product_ok || !remapped_ok || !single_line_format_ok ||
        !newline_format_ok || !control_format_ok)
        return 1;
    puts("battle action-message text checks: 10 passed (parser/dictionaries/formatting)");
    return 0;
}
