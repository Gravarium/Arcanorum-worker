#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, SLOT_VARIABLES = 0x7fd15cu };

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint16_t multiply_result;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x4216u)
        return (uint8_t)bus->multiply_result;
    if ((address & 0xffffu) == 0x4217u)
        return (uint8_t)(bus->multiply_result >> 8u);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if ((address & 0xffffu) == 0x4202u) {
        bus->multiply_a = value;
    } else if ((address & 0xffffu) == 0x4203u) {
        bus->multiply_result = (uint16_t)bus->multiply_a * value;
    }
}

static int Check(Bus *bus, uint8_t operand, uint8_t value,
                 uint8_t expected) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.accumulator = operand;
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    bus->bytes[0x00a7u] = 0u;
    bus->bytes[0x00a8u] = 0u;
    const unsigned variable = (unsigned)(operand - 0xfbu);
    bus->bytes[SLOT_VARIABLES + variable * 8u] = value;
    const Lufia2Memory memory = {Read, Write, bus, NULL, NULL};
    const Lufia2ExecutionResult result =
        Lufia2FieldResolveEventVariable(&memory, &cpu, NULL, NULL);
    const uint8_t actual = (uint8_t)cpu.accumulator;
    if (result.flow != LUFIA2_EXECUTION_RETURNED ||
        result.pc != 0x80e9ecu || actual != expected) {
        fprintf(stderr,
                "FAIL operand=$%02X value=$%02X flow=%u pc=$%06X got=$%02X expected=$%02X\n",
                operand, value, (unsigned)result.flow, result.pc,
                actual, expected);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u};
    if (!bus.bytes) return 2;
    unsigned checks = 0u;
    for (unsigned raw_operand = 0xfbu; raw_operand <= 0xffu; ++raw_operand) {
        const uint8_t operand = (uint8_t)raw_operand;
        const uint8_t values[] = {0x00u, 0x40u, 0xbfu, 0xc0u, 0xdfu, 0xe0u, 0xffu};
        const uint8_t expected[] = {0x00u, 0x40u, 0xbfu, 0x00u, 0x1fu, 0xe0u, 0xffu};
        for (unsigned i = 0u; i < sizeof(values) / sizeof(values[0]); ++i) {
            if (!Check(&bus, operand, values[i], expected[i])) {
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    printf("event slot-variable operand normalization checks: %u passed (selectors $FB-$FF, seven values each)\n",
           checks);
    free(bus.bytes);
    return 0;
}
