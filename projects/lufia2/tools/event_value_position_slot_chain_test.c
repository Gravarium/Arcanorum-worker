#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    SLOT_VARIABLES = 0x7fd15cu,
    SLOT_X = 0x7fd17cu,
    GLOBAL_VALUES = 0x7fd114u,
    POINT_X = 0x7fd1a3u,
    POINT_Y = 0x7fd1e3u
};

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

static uint8_t ResolveVariableChild(void *context, Lufia2CpuState *cpu,
                                    uint32_t target, uint32_t site,
                                    uint8_t frame) {
    const Lufia2Memory *memory = context;
    (void)site;
    if (target != 0x80e9bcu || frame != 2u)
        return 0u;
    const Lufia2ExecutionResult result =
        Lufia2FieldResolveEventVariable(memory, cpu, NULL, NULL);
    if (result.flow != LUFIA2_EXECUTION_RETURNED)
        return 0u;
    cpu->stack = (uint16_t)(cpu->stack + 2u);
    return 1u;
}

static int ResolveValue(Bus *bus, const Lufia2Memory *memory, uint8_t selector,
                        uint8_t local_value, uint8_t global_value,
                        uint8_t expected) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.accumulator = selector;
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.stack = 0x1ff0u;
    bus->bytes[0x00a7u] = 0u;
    bus->bytes[SLOT_VARIABLES + (uint32_t)(selector - 0xfbu) * 8u] = local_value;
    bus->bytes[GLOBAL_VALUES + (uint8_t)(local_value - 0xa0u)] = global_value;
    const Lufia2ExecutionResult result = Lufia2FieldResolveEventValue(
        memory, &cpu, ResolveVariableChild, (void *)memory);
    if (result.flow != LUFIA2_EXECUTION_RETURNED ||
        (uint8_t)cpu.accumulator != expected || cpu.stack != 0x1ff0u) {
        fprintf(stderr,
                "value selector $%02X local $%02X global $%02X -> $%02X expected $%02X flow=%u pc=$%06X S=$%04X\n",
                selector, local_value, global_value, (uint8_t)cpu.accumulator,
                expected, (unsigned)result.flow, result.pc, cpu.stack);
        return 0;
    }
    return 1;
}

static int ResolvePoint(Bus *bus, const Lufia2Memory *memory,
                        uint8_t value, uint8_t x, uint8_t y) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.accumulator = value;
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.stack = 0x1ff0u;
    bus->bytes[0x00a7u] = 0u;
    bus->bytes[POINT_X + (uint8_t)(value - 0xe0u)] = x;
    bus->bytes[POINT_Y + (uint8_t)(value - 0xe0u)] = y;
    const Lufia2ExecutionResult result = Lufia2FieldResolveEventPosition(
        memory, &cpu, ResolveVariableChild, (void *)memory);
    const uint16_t expected = (uint16_t)(((uint16_t)y << 8u) | x);
    if (result.flow != LUFIA2_EXECUTION_RETURNED ||
        cpu.accumulator != expected || cpu.stack != 0x1ff0u) {
        fprintf(stderr,
                "position value $%02X -> A=$%04X expected=$%04X flow=%u pc=$%06X S=$%04X\n",
                value, cpu.accumulator, expected, (unsigned)result.flow,
                result.pc, cpu.stack);
        return 0;
    }
    return 1;
}

static int ResolveLiteral(const Lufia2Memory *memory, uint8_t literal) {
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.accumulator = literal;
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.stack = 0x1ff0u;
    const Lufia2ExecutionResult result = Lufia2FieldResolveEventValue(
        memory, &cpu, ResolveVariableChild, (void *)memory);
    if (result.flow != LUFIA2_EXECUTION_RETURNED ||
        (uint8_t)cpu.accumulator != literal || cpu.stack != 0x1ff0u) {
        fprintf(stderr,
                "literal value $%02X resolved to $%02X, flow=%u stack=$%04X\n",
                literal, (uint8_t)cpu.accumulator, (unsigned)result.flow,
                cpu.stack);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    if (!ResolveValue(&bus, &memory, 0xfcu, 0xe5u, 0u, 0xe5u) ||
        !ResolvePoint(&bus, &memory, 0xe5u, 0x31u, 0x42u)) {
        free(bus.bytes);
        return 1;
    }
    checks += 2u;
    if (!ResolveValue(&bus, &memory, 0xfdu, 0xa3u, 0x37u, 0x37u)) {
        free(bus.bytes);
        return 1;
    }
    ++checks;
    if (!ResolveValue(&bus, &memory, 0xfeu, 0xbfu, 0x4au, 0x4au)) {
        free(bus.bytes);
        return 1;
    }
    ++checks;
    if (!ResolveValue(&bus, &memory, 0xffu, 0xe8u, 0u, 0xe8u) ||
        !ResolvePoint(&bus, &memory, 0xe8u, 0x56u, 0x78u)) {
        free(bus.bytes);
        return 1;
    }
    checks += 2u;
    for (unsigned literal = 0xe0u; literal <= 0xfau; ++literal) {
        if (!ResolveLiteral(&memory, (uint8_t)literal)) {
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    printf("event value/position slot-chain checks: %u passed (including raw $E0-$FA value literals)\n",
           checks);
    free(bus.bytes);
    return 0;
}
