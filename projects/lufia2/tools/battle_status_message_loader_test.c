#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ACTION_WORK = 0x7ff44eu,
    SELECTOR = ACTION_WORK + 0x0au,
    STATUS_TABLE = 0x85f2d7u,
    PALETTE_FADE = 0x1262u,
    WAIT_COUNTER = 0x1264u,
    MESSAGE_BUFFER = 0x1269u,
    PAYLOAD = 0x859000u
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Physical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (offset < 0x2000u &&
        (bank < 0x40u || (bank >= 0x80u && bank < 0xc0u)))
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Physical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Physical(address)] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[Physical(address)] = (uint8_t)value;
    bus->bytes[Physical(address + 1u)] = (uint8_t)(value >> 8);
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[Physical(address)] |
        ((uint16_t)bus->bytes[Physical(address + 1u)] << 8));
}

static int Run(Bus *bus, Lufia2Memory *memory, uint16_t selector,
               uint32_t table_entry, uint16_t data_pointer, uint8_t palette,
               uint8_t payload_seed, int expect_payload) {
    Lufia2CpuState cpu = {0};
    const uint16_t stack = 0x1ff0u;
    Write16(bus, SELECTOR, selector);
    Write16(bus, table_entry, data_pointer);
    bus->bytes[0x850000u | data_pointer] = palette;
    for (unsigned i = 0; i < 37u; ++i)
        bus->bytes[(0x850000u | data_pointer) + 1u + i] =
            (uint8_t)(payload_seed + i);
    Write(bus, PALETTE_FADE, 0xacu);
    for (unsigned i = 0; i < 38u; ++i)
        Write(bus, MESSAGE_BUFFER + i, 0xcdu);
    Write16(bus, WAIT_COUNTER, 0x5aa5u);

    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = stack;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    const Lufia2ExecutionResult result = Lufia2BattleLoadStatusMessage(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x859577u ||
        cpu.stack != stack || cpu.data_bank != 0x7eu) {
        fprintf(stderr, "FAIL selector=$%04X return/context mismatch\n", selector);
        return 0;
    }
    if (Read16(bus, WAIT_COUNTER) != 0x5aa5u) {
        fprintf(stderr, "FAIL loader changed wait counter for selector=$%04X\n", selector);
        return 0;
    }
    if (expect_payload) {
        if (Read(bus, PALETTE_FADE) != palette) {
            fprintf(stderr, "FAIL palette selector=$%04X\n", selector);
            return 0;
        }
        for (unsigned i = 0; i < 37u; ++i) {
            const uint8_t expected = (uint8_t)(payload_seed + i);
            if (Read(bus, MESSAGE_BUFFER + i) != expected) {
                fprintf(stderr, "FAIL payload selector=$%04X offset=%u\n",
                        selector, i);
                return 0;
            }
        }
        if (Read(bus, MESSAGE_BUFFER + 37u) != 0xcdu) {
            fprintf(stderr, "FAIL payload overrun selector=$%04X\n", selector);
            return 0;
        }
    } else {
        if (Read(bus, PALETTE_FADE) != 0xacu ||
            Read16(bus, MESSAGE_BUFFER) != 0u ||
            Read(bus, MESSAGE_BUFFER + 2u) != 0xcdu) {
            fprintf(stderr, "FAIL zero-selector contract\n");
            return 0;
        }
    }
    return 1;
}

int main(void) {
    Bus bus = { calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };

    const int zero_ok = Run(&bus, &memory, 0u, STATUS_TABLE, 0x9000u,
                            0x51u, 0x20u, 0);
    const int one_ok = Run(&bus, &memory, 1u, STATUS_TABLE, 0x9100u,
                           0x62u, 0x40u, 1);
    const uint32_t high_byte_entry =
        0x850000u | (uint16_t)(0xf2d7u + (uint16_t)((0x0100u - 1u) << 1));
    const int high_byte_ok = Run(&bus, &memory, 0x0100u, high_byte_entry,
                                 0x9200u, 0x73u, 0x60u, 1);

    free(bus.bytes);
    if (!zero_ok || !one_ok || !high_byte_ok) return 1;
    puts("battle status-message loader checks: 3 passed (synthetic table/payload)");
    return 0;
}
