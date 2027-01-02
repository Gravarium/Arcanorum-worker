#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_state_commands.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, SCRIPT_BANK = 0x09b9u,
       OPERAND_ADDRESS = 0x808100u, TEST_ADD = 0xb7a6u,
       TEST_SUBTRACT = 0xb7b4u, TEST_SET = 0xb7c2u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static bool RunCase(const Lufia2Memory *memory, Bus *bus, uint16_t handler,
                    uint8_t selector, uint16_t operand, uint16_t initial,
                    uint16_t expected) {
    const uint8_t scaled_selector = (uint8_t)(selector << 1);
    const uint32_t target = WRAM + WRAM_CGRAM_BUFFER + scaled_selector;
    bus->bytes[WRAM + SCRIPT_BANK] = 0x80u;
    bus->bytes[OPERAND_ADDRESS] = selector;
    bus->bytes[OPERAND_ADDRESS + 1u] = (uint8_t)operand;
    bus->bytes[OPERAND_ADDRESS + 2u] = (uint8_t)(operand >> 8);
    for (unsigned i = 0u; i < WRAM_CGRAM_BUFFER_COUNT; ++i)
        bus->bytes[WRAM + WRAM_CGRAM_BUFFER + i] = 0xa5u;
    Write16(bus, target, initial);
    bus->bytes[WRAM + 0x73u] = 0x5au;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x8100u;
    cpu.x = 0x2468u;
    cpu.accumulator_is_8_bit = 1u;

    if (!Lufia2TextExecuteStateCommand(memory, &cpu, handler) ||
        Read16(bus, target) != expected || bus->bytes[WRAM + 0x73u] != 1u ||
        cpu.y != 0x8103u || cpu.x != (uint8_t)(selector << 1) || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x80u || cpu.data_bank != 0x80u ||
        !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.direct_page) {
        fprintf(stderr, "palette handler=$%04X selector=$%02X operand=$%04X initial=$%04X got=$%04X expected=$%04X Y=$%04X S=$%04X\n",
            handler, selector, operand, initial, Read16(bus, target), expected,
            cpu.y, cpu.stack);
        return false;
    }
    for (unsigned i = 0u; i < WRAM_CGRAM_BUFFER_COUNT; ++i) {
        if (WRAM + WRAM_CGRAM_BUFFER + i != target &&
            WRAM + WRAM_CGRAM_BUFFER + i != target + 1u &&
            bus->bytes[WRAM + WRAM_CGRAM_BUFFER + i] != 0xa5u) {
            fprintf(stderr, "palette handler=$%04X wrote outside selected word at offset $%02X\n",
                handler, i);
            return false;
        }
    }
    return true;
}

static bool RunBankWrappedSet(const Lufia2Memory *memory, Bus *bus) {
    const uint8_t selector = 0x35u;
    const uint16_t operand = 0xa17cu;
    const uint32_t target = WRAM + WRAM_CGRAM_BUFFER + 2u * selector;
    bus->bytes[WRAM + SCRIPT_BANK] = 0x80u;
    bus->bytes[0x80fffeu] = selector;
    bus->bytes[0x80ffffu] = (uint8_t)operand;
    bus->bytes[0x818000u] = (uint8_t)(operand >> 8);
    for (unsigned i = 0u; i < WRAM_CGRAM_BUFFER_COUNT; ++i)
        bus->bytes[WRAM + WRAM_CGRAM_BUFFER + i] = 0x5au;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.y = 0xfffeu;
    cpu.accumulator_is_8_bit = 1u;

    if (!Lufia2TextExecuteStateCommand(memory, &cpu, TEST_SET) ||
        Read16(bus, target) != operand || cpu.y != 0x8001u ||
        cpu.data_bank != 0x81u || bus->bytes[WRAM + SCRIPT_BANK] != 0x81u ||
        cpu.stack != 0x1ff0u || cpu.program_bank != 0x80u ||
        !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.direct_page) {
        fprintf(stderr, "palette bank wrap: got=$%04x expected=$%04x Y=$%04x DB=$%02x script-bank=$%02x S=$%04x\n",
                Read16(bus, target), operand, cpu.y, cpu.data_bank,
                bus->bytes[WRAM + SCRIPT_BANK], cpu.stack);
        return false;
    }
    for (unsigned i = 0u; i < WRAM_CGRAM_BUFFER_COUNT; ++i) {
        if (WRAM + WRAM_CGRAM_BUFFER + i != target &&
            WRAM + WRAM_CGRAM_BUFFER + i != target + 1u &&
            bus->bytes[WRAM + WRAM_CGRAM_BUFFER + i] != 0x5au) {
            fprintf(stderr, "palette bank wrap wrote outside selected word at offset $%02X\n", i);
            return false;
        }
    }
    return true;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    static const uint16_t boundaries[] = {0u, 1u, 0x7fffu, 0x8000u, 0xfffeu, 0xffffu};
    const uint16_t handlers[] = {TEST_ADD, TEST_SUBTRACT, TEST_SET};

    for (unsigned h = 0u; h < 3u; ++h) {
        for (unsigned selector = 0u; selector < 256u; ++selector) {
            for (unsigned initial_index = 0u; initial_index < 6u; ++initial_index) {
                for (unsigned operand_index = 0u; operand_index < 6u; ++operand_index) {
                    const uint16_t initial = boundaries[initial_index];
                    const uint16_t operand = boundaries[operand_index];
                    uint16_t expected = operand;
                    if (handlers[h] == TEST_ADD) expected = (uint16_t)(initial + operand);
                    else if (handlers[h] == TEST_SUBTRACT) expected = (uint16_t)(initial - operand);
                    if (!RunCase(&memory, &bus, handlers[h], (uint8_t)selector,
                                 operand, initial, expected)) {
                        free(bus.bytes);
                        return 1;
                    }
                    ++checks;
                }
            }
        }
    }

    for (unsigned h = 0u; h < 2u; ++h) {
        for (unsigned initial_index = 0u; initial_index < 4u; ++initial_index) {
            const uint16_t initial = (uint16_t)(0x1357u * (initial_index + 1u));
            for (unsigned operand = 0u; operand <= 0xffffu; ++operand) {
                const uint16_t expected = h == 0u
                    ? (uint16_t)(initial + operand) : (uint16_t)(initial - operand);
                if (!RunCase(&memory, &bus, handlers[h], (uint8_t)(0x31u + initial_index),
                             (uint16_t)operand, initial, expected)) {
                    free(bus.bytes);
                    return 1;
                }
                ++checks;
            }
        }
    }

    for (unsigned selector = 0u; selector < 5u; ++selector) {
        for (unsigned operand = 0u; operand <= 0xffffu; ++operand) {
            if (!RunCase(&memory, &bus, TEST_SET, (uint8_t)(selector * 37u),
                         (uint16_t)operand, 0xdead, (uint16_t)operand)) {
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }

    if (!RunBankWrappedSet(&memory, &bus)) {
        free(bus.bytes);
        return 1;
    }
    ++checks;

    free(bus.bytes);
    printf("text palette-word handlers: %u checks passed (selector boundaries; exhaustive 16-bit arithmetic; three-byte command crossing $FFFF→next bank)\n", checks);
    return 0;
}
