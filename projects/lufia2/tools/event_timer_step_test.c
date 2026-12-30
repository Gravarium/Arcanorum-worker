#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lufia2/event_timer_steps.h"

typedef struct TestBus { uint8_t *bytes; } TestBus;
static uint8_t read_byte(void *context, uint32_t address) {
    return ((TestBus *)context)->bytes[address & 0xffffffu];
}
static void write_byte(void *context, uint32_t address, uint8_t value) {
    ((TestBus *)context)->bytes[address & 0xffffffu] = value;
}
static int expect_pc(const char *label, Lufia2ExecutionResult got, uint32_t expected) {
    if (got.flow != LUFIA2_EXECUTION_BOUNDARY || got.pc != expected) {
        fprintf(stderr, "%s: flow=%u pc=%06x expected=%06x\n", label,
                (unsigned)got.flow, (unsigned)got.pc, (unsigned)expected);
        return 0;
    }
    return 1;
}
static void init_cpu(Lufia2CpuState *cpu) {
    memset(cpu, 0, sizeof(*cpu));
    cpu->stack = 0x1ff0u;
    cpu->data_bank = 0x7eu;
    cpu->program_bank = 0x80u;
    cpu->accumulator_is_8_bit = 1u;
}
int main(void) {
    TestBus bus = {calloc(0x1000000u, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    Lufia2ExecutionResult result;
    unsigned checks = 0u;

    init_cpu(&cpu);
    bus.bytes[0x7fd18cu] = 0x81u;
    result = Lufia2FieldEventTimerStep(&memory, &cpu, 0x80cbaeu);
    if (!expect_pc("armed due timer", result, 0x80cbccu)) return 1;
    if (bus.bytes[0x7fd18cu] != 0x80u) {
        fprintf(stderr, "due timer was not decremented to $80\n"); return 1;
    }
    checks += 2u;

    memset(bus.bytes + 0x7fd18cu, 0, 8u);
    init_cpu(&cpu);
    bus.bytes[0x7fd18cu] = 0x80u;
    bus.bytes[0x7fd18du] = 0x82u;
    result = Lufia2FieldEventTimerStep(&memory, &cpu, 0x80cbaeu);
    if (!expect_pc("first pair", result, 0x80cbbdu)) return 1;
    if (bus.bytes[0x7fd18cu] != 0x7fu || bus.bytes[0x7fd18du] != 0x81u) {
        fprintf(stderr, "delay countdown/disarm mismatch\n"); return 1;
    }
    checks += 3u;
    result = Lufia2FieldEventTimerStep(&memory, &cpu, 0x80cbbdu);
    if (!expect_pc("slots 2-3", result, 0x80cbbdu)) return 1;
    result = Lufia2FieldEventTimerStep(&memory, &cpu, 0x80cbbdu);
    if (!expect_pc("slots 4-5", result, 0x80cbbdu)) return 1;
    result = Lufia2FieldEventTimerStep(&memory, &cpu, 0x80cbbdu);
    if (!expect_pc("slots 6-7", result, 0x80cbf6u)) return 1;
    checks += 3u;
    result = Lufia2FieldEventTimerStep(&memory, &cpu, 0x80cbf6u);
    if (!expect_pc("reverse scan 7-6", result, 0x80cbf9u)) return 1;
    result = Lufia2FieldEventTimerStep(&memory, &cpu, 0x80cbf9u);
    if (!expect_pc("reverse scan 5-4", result, 0x80cbf9u)) return 1;
    result = Lufia2FieldEventTimerStep(&memory, &cpu, 0x80cbf9u);
    if (!expect_pc("reverse scan 3-2", result, 0x80cbf9u)) return 1;
    result = Lufia2FieldEventTimerStep(&memory, &cpu, 0x80cbf9u);
    if (!expect_pc("find slot 1", result, 0x80cc09u)) return 1;
    checks += 4u;

    /* Exhaust the first timer byte and its decrement/due/disarm behavior. */
    for (unsigned value = 0u; value <= 255u; ++value) {
        memset(bus.bytes + 0x7fd18cu, 0, 8u);
        init_cpu(&cpu);
        bus.bytes[0x7fd18cu] = (uint8_t)value;
        result = Lufia2FieldEventTimerStep(&memory, &cpu, 0x80cbaeu);
        const uint8_t expected_timer = (value & 0x80u)
            ? (uint8_t)(value - 1u) : (uint8_t)value;
        const uint32_t expected_pc = value == 0x81u
            ? 0x80cbccu : 0x80cbbdu;
        if (!expect_pc("exhaustive timer byte", result, expected_pc)) return 1;
        if (bus.bytes[0x7fd18cu] != expected_timer ||
            bus.bytes[0x7fd18du] != 0u) {
            fprintf(stderr,
                    "timer byte $%02X: slot0=$%02X expected=$%02X slot1=$%02X\n",
                    value, bus.bytes[0x7fd18cu], expected_timer,
                    bus.bytes[0x7fd18du]);
            return 1;
        }
        ++checks;
    }
    printf("event timer step checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
