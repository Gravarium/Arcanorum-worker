#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    SLOT_VARIABLES = 0x7fd15cu,
    SLOT_VARIABLE_FIRST = 0xfbu,
    SLOT_COUNT = 8u,
    SLOT_STRIDE = 8u,
    SLOT_INDEX_DP = 0x00a7u,
    MULTIPLIER_A = 0x4202u,
    MULTIPLIER_B = 0x4203u,
    MULTIPLIER_LOW = 0x4216u,
    MULTIPLIER_HIGH = 0x4217u
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiplier_a;
    uint16_t multiplier_result;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    const uint16_t offset = (uint16_t)address;
    if (offset == MULTIPLIER_LOW)
        return (uint8_t)bus->multiplier_result;
    if (offset == MULTIPLIER_HIGH)
        return (uint8_t)(bus->multiplier_result >> 8u);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if ((uint16_t)address == MULTIPLIER_A) {
        bus->multiplier_a = value;
    } else if ((uint16_t)address == MULTIPLIER_B) {
        bus->multiplier_result = (uint16_t)bus->multiplier_a * value;
    }
}

static uint8_t ExpectedVariable(uint8_t value) {
    if (value >= 0xc0u && value < 0xe0u)
        return (uint8_t)(value - 0xc0u);
    return value;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u), .multiplier_a = 0u,
               .multiplier_result = 0u};
    if (!bus.bytes)
        return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;

    for (unsigned selector = SLOT_VARIABLE_FIRST; selector <= 0xffu; ++selector) {
        for (unsigned slot = 0u; slot < SLOT_COUNT; ++slot) {
            const uint32_t address = SLOT_VARIABLES +
                (uint32_t)(selector - SLOT_VARIABLE_FIRST) * SLOT_STRIDE + slot;
            for (unsigned value = 0u; value <= 0xffu; ++value) {
                bus.bytes[0x00a7u] = (uint8_t)slot;
                bus.bytes[address] = (uint8_t)value;

                Lufia2CpuState cpu;
                memset(&cpu, 0, sizeof(cpu));
                cpu.accumulator = (uint16_t)selector;
                cpu.program_bank = 0x80u;
                cpu.data_bank = 0x91u;
                cpu.stack = 0x1ff0u;
                cpu.y = 0x4567u;
                cpu.accumulator_is_8_bit = 1u;

                const Lufia2ExecutionResult result =
                    Lufia2FieldResolveEventVariable(&memory, &cpu, NULL, NULL);
                const uint8_t expected = ExpectedVariable((uint8_t)value);
                if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                    result.pc != 0x80e9ecu || (uint8_t)cpu.accumulator != expected ||
                    cpu.program_bank != 0x80u || cpu.data_bank != 0x91u ||
                    cpu.stack != 0x1ff0u || cpu.y != 0x4567u ||
                    !cpu.accumulator_is_8_bit) {
                    fprintf(stderr,
                            "event variable selector=$%02X slot=%u value=$%02X -> $%02X expected=$%02X flow=%u pc=$%06X S=$%04X\n",
                            selector, slot, value, (uint8_t)cpu.accumulator,
                            expected, (unsigned)result.flow, result.pc, cpu.stack);
                    free(bus.bytes);
                    return 1;
                }
                ++checks;
            }
        }
    }

    printf("event variable exhaustive checks: %u passed (selectors $FB-$FF, 8 slots, all byte values)\n",
           checks);
    free(bus.bytes);
    return 0;
}
