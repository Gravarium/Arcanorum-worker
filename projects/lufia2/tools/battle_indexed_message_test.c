#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    MESSAGE_TABLE_BASE = 0xa5df00u,
    MESSAGE_COUNT_ADDRESS = 0xa51266u,
    MESSAGE_TEXT_ADDRESS = 0xa51269u,
    MESSAGE_COUNT = 78u,
    MESSAGE_TEXT_OFFSET_BASE = 0x0200u,
    MESSAGE_STRIDE = 4u
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static int TestValidIndex(Bus *bus, const Lufia2Memory *memory, uint8_t index) {
    const uint16_t text_offset = (uint16_t)(MESSAGE_TEXT_OFFSET_BASE +
        (uint16_t)index * MESSAGE_STRIDE);
    const uint32_t text_address = 0xa50000u + 0xdf00u + text_offset;
    const uint32_t table_address = MESSAGE_TABLE_BASE + (uint32_t)index * 2u;
    const uint8_t expected[] = {
        (uint8_t)('A' + index % 26u),
        (uint8_t)('a' + index % 26u),
        (uint8_t)(0x80u + index),
        0u
    };

    Write16(bus, table_address, text_offset);
    for (unsigned byte = 0; byte < sizeof(expected); ++byte)
        bus->bytes[text_address + byte] = expected[byte];
    for (unsigned byte = 0; byte < sizeof(expected); ++byte)
        bus->bytes[MESSAGE_TEXT_ADDRESS + byte] = 0xeeu;
    bus->bytes[MESSAGE_COUNT_ADDRESS] = 0xeeu;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = (uint16_t)(0xa500u | index);
    cpu.x = 0x1357u;
    cpu.y = 0x2468u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.carry = 1u;
    cpu.overflow = 1u;
    cpu.negative = 1u;

    const Lufia2ExecutionResult result =
        Lufia2BattleLoadIndexedMessage(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x8595fdu ||
        cpu.stack != 0x1ff0u || cpu.data_bank != 0x97u ||
        cpu.accumulator != (uint16_t)(0xa500u | index) ||
        cpu.x != 0x1357u || cpu.y != 0x2468u ||
        cpu.accumulator_is_8_bit != 1u || cpu.index_is_8_bit != 0u ||
        cpu.carry != 1u || cpu.overflow != 1u || cpu.negative != 1u || cpu.zero != 0u ||
        bus->bytes[MESSAGE_COUNT_ADDRESS] != 1u) {
        fprintf(stderr, "FAIL valid index %u: flow=%u pc=$%06X DB=$%02X S=$%04X count=%u\n",
                index, (unsigned)result.flow, result.pc, cpu.data_bank,
                cpu.stack, bus->bytes[MESSAGE_COUNT_ADDRESS]);
        return 0;
    }
    for (unsigned byte = 0; byte < sizeof(expected); ++byte) {
        if (bus->bytes[MESSAGE_TEXT_ADDRESS + byte] != expected[byte]) {
            fprintf(stderr, "FAIL index %u text byte %u: $%02X != $%02X\n",
                    index, byte, bus->bytes[MESSAGE_TEXT_ADDRESS + byte], expected[byte]);
            return 0;
        }
    }
    return 1;
}

static int TestRejectedIndex(Bus *bus, const Lufia2Memory *memory, uint8_t index) {
    bus->bytes[MESSAGE_COUNT_ADDRESS] = 0x5au;
    for (unsigned byte = 0; byte < 4u; ++byte)
        bus->bytes[MESSAGE_TEXT_ADDRESS + byte] = (uint8_t)(0x90u + byte);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = (uint16_t)(0xa500u | index);
    cpu.x = 0x1357u;
    cpu.y = 0x2468u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result =
        Lufia2BattleLoadIndexedMessage(memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x8595c6u && cpu.stack == 0x1ff0u &&
        cpu.resume_pc == 0x8595c6u &&
        cpu.data_bank == 0x97u && cpu.accumulator == (uint16_t)(0xa500u | index) &&
        cpu.x == 0x1357u && cpu.y == 0x2468u &&
        bus->bytes[MESSAGE_COUNT_ADDRESS] == 0x5au &&
        bus->bytes[MESSAGE_TEXT_ADDRESS] == 0x90u &&
        bus->bytes[MESSAGE_TEXT_ADDRESS + 1u] == 0x91u &&
        bus->bytes[MESSAGE_TEXT_ADDRESS + 2u] == 0x92u &&
        bus->bytes[MESSAGE_TEXT_ADDRESS + 3u] == 0x93u;
    if (!ok)
        fprintf(stderr, "FAIL rejected index %u: flow=%u pc=$%06X S=$%04X\n",
                index, (unsigned)result.flow, result.pc, cpu.stack);
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};

    unsigned passed = 0u;
    for (unsigned index = 0; index < MESSAGE_COUNT; ++index)
        passed += (unsigned)TestValidIndex(&bus, &memory, (uint8_t)index);
    for (unsigned index = MESSAGE_COUNT; index <= UINT8_MAX; ++index)
        passed += (unsigned)TestRejectedIndex(&bus, &memory, (uint8_t)index);

    const unsigned expected = MESSAGE_COUNT + 256u - MESSAGE_COUNT;
    if (passed != expected) {
        fprintf(stderr, "indexed-message checks: %u/%u passed\n", passed, expected);
        free(bus.bytes);
        return 1;
    }
    printf("indexed-message loader checks: %u passed\n", passed);
    free(bus.bytes);
    return 0;
}
