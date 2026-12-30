#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/ancient_cave.h"
#include "lufia2/execution.h"

enum {
    BUS_SIZE = 0x1000000u,
    RANDOM_TABLE = 0x800521u,
    RANDOM_INDEX = 0x800559u,
};

typedef struct TestBus {
    uint8_t *bytes;
    uint16_t m7a;
    uint8_t m7b;
    bool m7a_high_next;
} TestBus;

static uint8_t read_byte(void *context, uint32_t address) {
    TestBus *bus = (TestBus *)context;
    if ((address & 0xffffu) == 0x2135u)
        return (uint8_t)(((uint32_t)bus->m7a * bus->m7b) >> 8);
    return bus->bytes[address & 0xffffffu];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = (TestBus *)context;
    if ((address & 0xffffu) == 0x211bu) {
        if (bus->m7a_high_next)
            bus->m7a = (uint16_t)((bus->m7a & 0x00ffu) | ((uint16_t)value << 8));
        else
            bus->m7a = (uint16_t)((bus->m7a & 0xff00u) | value);
        bus->m7a_high_next = !bus->m7a_high_next;
    } else if ((address & 0xffffu) == 0x211cu) {
        bus->m7b = value;
    }
    bus->bytes[address & 0xffffffu] = value;
}

static void init_cpu(Lufia2CpuState *cpu) {
    memset(cpu, 0, sizeof(*cpu));
    cpu->stack = 0x1ff0u;
    cpu->data_bank = 0x7eu;
    cpu->program_bank = 0x83u;
    cpu->accumulator_is_8_bit = 1u;
}

static int expect_a(const char *label, Lufia2ExecutionResult result,
                    const Lufia2CpuState *cpu, uint8_t expected) {
    const uint8_t actual = (uint8_t)cpu->accumulator;
    if (result.flow != LUFIA2_EXECUTION_RETURNED || actual != expected) {
        fprintf(stderr, "%s: flow=%u A=$%02x expected=$%02x\n", label,
                (unsigned)result.flow, (unsigned)actual, (unsigned)expected);
        return 0;
    }
    return 1;
}

int main(void) {
    TestBus bus = {0};
    Lufia2Memory memory;
    Lufia2CpuState cpu;
    unsigned checks = 0u;

    bus.bytes = (uint8_t *)calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    memory = (Lufia2Memory){read_byte, write_byte, &bus, NULL, NULL};

    init_cpu(&cpu);
    cpu.accumulator = 255u;
    bus.bytes[RANDOM_TABLE + 1u] = 255u;
    bus.bytes[RANDOM_INDEX] = 0u;
    if (!expect_a("scaled byte product",
                  Lufia2CaveDrawRandomBelow(&memory, &cpu), &cpu, 254u))
        return 1;
    if (bus.bytes[RANDOM_INDEX] != 1u) {
        fprintf(stderr, "scaled byte draw did not advance RNG index once\n");
        return 1;
    }
    checks += 2u;

    for (unsigned bound = 0u; bound <= 255u; ++bound) {
        for (unsigned draw = 0u; draw <= 255u; ++draw) {
            init_cpu(&cpu);
            cpu.accumulator = (uint16_t)bound;
            bus.m7a = 0u;
            bus.m7b = 0u;
            bus.m7a_high_next = false;
            bus.bytes[RANDOM_TABLE + 1u] = (uint8_t)draw;
            bus.bytes[RANDOM_INDEX] = 0u;
            const uint8_t expected = (uint8_t)((bound * draw) >> 8);
            const Lufia2ExecutionResult exhaustive =
                Lufia2CaveDrawRandomBelow(&memory, &cpu);
            if (exhaustive.flow != LUFIA2_EXECUTION_RETURNED ||
                (uint8_t)cpu.accumulator != expected ||
                bus.bytes[RANDOM_INDEX] != 1u) {
                fprintf(stderr,
                        "scaled byte exhaustive mismatch: bound=%u draw=%u got=$%02x expected=$%02x index=$%02x\n",
                        bound, draw, (unsigned)(uint8_t)cpu.accumulator,
                        expected, (unsigned)bus.bytes[RANDOM_INDEX]);
                return 1;
            }
            checks++;
        }
    }

    init_cpu(&cpu);
    cpu.accumulator = 255u;
    bus.bytes[RANDOM_TABLE + 1u] = 255u;
    bus.bytes[RANDOM_INDEX] = 0u;
    const Lufia2ExecutionResult indexed = Lufia2CaveDrawRandomIndex(&memory, &cpu);
    if (indexed.flow != LUFIA2_EXECUTION_RETURNED || cpu.x != 0x00fcu ||
        bus.bytes[RANDOM_INDEX] != 1u) {
        fprintf(stderr, "doubled random index mismatch: flow=%u X=$%04x index=$%02x\n",
                (unsigned)indexed.flow, (unsigned)cpu.x,
                (unsigned)bus.bytes[RANDOM_INDEX]);
        return 1;
    }
    checks += 2u;

    for (unsigned first = 0u; first <= 254u; ++first) {
        for (unsigned second = 0u; second <= 254u; ++second) {
            init_cpu(&cpu);
            cpu.accumulator = 255u;
            bus.m7a = 0u;
            bus.m7b = 0u;
            bus.m7a_high_next = false;
            /* With bound $FF, draw s+1 scales to every reachable byte s (0..$FE). */
            bus.bytes[RANDOM_TABLE + 1u] = (uint8_t)(first + 1u);
            bus.bytes[RANDOM_TABLE + 2u] = (uint8_t)(second + 1u);
            bus.bytes[RANDOM_INDEX] = 0u;
            const uint8_t expected = (uint8_t)(first + second) >> 1;
            const Lufia2ExecutionResult mean =
                Lufia2CaveDrawRandomMean(&memory, &cpu);
            if (mean.flow != LUFIA2_EXECUTION_RETURNED ||
                (uint8_t)cpu.accumulator != expected ||
                bus.bytes[RANDOM_INDEX] != 2u) {
                fprintf(stderr,
                        "scaled-byte mean exhaustive mismatch: first=%u second=%u got=$%02x expected=$%02x index=$%02x\n",
                        first, second, (unsigned)(uint8_t)cpu.accumulator,
                        expected, (unsigned)bus.bytes[RANDOM_INDEX]);
                return 1;
            }
            checks++;
        }
    }

    init_cpu(&cpu);
    cpu.accumulator = 255u;
    bus.bytes[RANDOM_TABLE + 1u] = 255u;
    bus.bytes[RANDOM_TABLE + 2u] = 255u;
    bus.bytes[RANDOM_INDEX] = 0u;
    if (!expect_a("wrapped two-draw mean",
                  Lufia2CaveDrawRandomMean(&memory, &cpu), &cpu, 126u))
        return 1;
    if (bus.bytes[RANDOM_INDEX] != 2u) {
        fprintf(stderr, "mean draw did not advance RNG index twice\n");
        return 1;
    }
    checks += 2u;

    init_cpu(&cpu);
    cpu.program_bank = 0x82u;
    const Lufia2ExecutionResult handoff = Lufia2CaveDrawRandomBelow(&memory, &cpu);
    if (handoff.flow != LUFIA2_EXECUTION_BOUNDARY || handoff.pc != 0x839e1bu) {
        fprintf(stderr, "invalid entry context did not hand off at $83:9E1B\n");
        return 1;
    }
    checks++;

    printf("ancient cave random checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
