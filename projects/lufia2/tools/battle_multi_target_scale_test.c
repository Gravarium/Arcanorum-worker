#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include "lufia2/system.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    INITIAL_MASK = 0x7ff4d8u,
    SOURCE = 0x7f2000u,
    WORKING = 0x7f3000u,
    SOURCE_PTR = 0xb5u,
    WORKING_PTR = 0xb8u,
    TARGET_COUNT = 0x09f3u,
    ACTION_TARGET_COUNT = 0x0a05u,
    SCALE_TABLE = 0x859e9bu
};
typedef struct Bus {
    uint8_t *bytes;
    uint16_t dividend;
    uint16_t quotient;
    uint8_t multiplier_a;
    uint8_t multiplier_b;
    uint16_t product;
    unsigned divide_calls;
} Bus;
typedef struct TestContext { const Lufia2Memory *memory; unsigned multiply_calls; unsigned target_calls; } TestContext;
static uint8_t Read(void *ctx, uint32_t address) {
    Bus *bus = ctx;
    address &= 0x00ffffffu;
    if (address == 0x4214u) return (uint8_t)bus->quotient;
    if (address == 0x4215u) return (uint8_t)(bus->quotient >> 8);
    if (address == 0x4216u) return (uint8_t)bus->product;
    if (address == 0x4217u) return (uint8_t)(bus->product >> 8);
    return bus->bytes[address];
}
static void Write(void *ctx, uint32_t address, uint8_t value) {
    Bus *bus = ctx;
    address &= 0x00ffffffu;
    if (address == 0x4202u) bus->multiplier_a = value;
    else if (address == 0x4203u) { bus->multiplier_b = value; bus->product = (uint16_t)(bus->multiplier_a * bus->multiplier_b); }
    else if (address == 0x4204u) bus->dividend = (uint16_t)((bus->dividend & 0xff00u) | value);
    else if (address == 0x4205u) bus->dividend = (uint16_t)((bus->dividend & 0x00ffu) | ((uint16_t)value << 8));
    else if (address == 0x4206u) { bus->quotient = value ? (uint16_t)(bus->dividend / value) : 0xffffu; ++bus->divide_calls; }
    bus->bytes[address] = value;
}
static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    TestContext *ctx = context;
    if (target == 0x80834cu) {
        (void)Lufia2Multiply16By8(ctx->memory, cpu);
        ++ctx->multiply_calls;
    } else if (target == 0x85d025u || target == 0x85d0cdu || target == 0x85d94fu) {
        ++ctx->target_calls;
        cpu->carry = 0u;
    } else {
        fprintf(stderr, "unexpected child target=$%06X site=$%06X\n", target, site);
        return 0u;
    }
    if (frame_size == 3u) SimulateRtlFrame(ctx->memory, cpu);
    else SimulateRtsFrame(ctx->memory, cpu);
    return 1u;
}
static void Fail(const char *label, uint16_t actual, uint16_t expected) {
    fprintf(stderr, "FAIL %s actual=$%04X expected=$%04X\n", label, actual, expected);
    exit(1);
}
int main(void) {
    Bus bus = { 0 };
    bus.bytes = calloc(BUS_SIZE, 1u);
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    TestContext context = { &memory, 0u, 0u };
    Lufia2CpuState cpu = { 0 };
    if (!bus.bytes) return 2;
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[SOURCE_PTR] = 0x00u;
    bus.bytes[SOURCE_PTR + 1u] = 0x20u;
    bus.bytes[SOURCE_PTR + 2u] = 0x7fu;
    bus.bytes[WORKING_PTR] = 0x00u;
    bus.bytes[WORKING_PTR + 1u] = 0x30u;
    bus.bytes[WORKING_PTR + 2u] = 0x7fu;
    Write16(&bus, INITIAL_MASK, 0x0003u);
    Write16(&bus, SOURCE + 12u, 0x0100u);
    Write16(&bus, SOURCE + 20u, (uint16_t)-101);
    Write16(&bus, SOURCE + 26u, 101u);
    Write16(&bus, SOURCE + 32u, (uint16_t)-5);
    Write16(&bus, SOURCE + 92u, 9u);
    Write16(&bus, SOURCE + 120u, 99u); /* synthetic status-chance word */
    bus.bytes[SCALE_TABLE + 2u] = 0x80u; /* synthetic 128/256 factor */
    const Lufia2ExecutionResult result = Lufia2BattlePrepareTargetedAction(
        &memory, &cpu, Child, &context);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85cf67u)
        Fail("return PC", (uint16_t)result.pc, 0xcf67u);
    if (Read16(&bus, SOURCE + 20u) != (uint16_t)-50) Fail("negative scaled field", Read16(&bus, SOURCE + 20u), (uint16_t)-50);
    if (Read16(&bus, SOURCE + 26u) != 50u) Fail("positive divided field", Read16(&bus, SOURCE + 26u), 50u);
    if (Read16(&bus, SOURCE + 32u) != (uint16_t)-2) Fail("negative fractional truncation", Read16(&bus, SOURCE + 32u), (uint16_t)-2);
    if (Read16(&bus, SOURCE + 92u) != 4u) Fail("second field range divided", Read16(&bus, SOURCE + 92u), 4u);
    if (Read16(&bus, SOURCE + 120u) != 49u) Fail("status-chance field divided", Read16(&bus, SOURCE + 120u), 49u);
    if (bus.bytes[TARGET_COUNT] != 2u || bus.bytes[ACTION_TARGET_COUNT] != 2u) Fail("target count", bus.bytes[TARGET_COUNT], 2u);
    if (context.multiply_calls != 2u) Fail("multiply child calls", (uint16_t)context.multiply_calls, 2u);
    if (context.target_calls != 6u) Fail("target child calls", (uint16_t)context.target_calls, 6u);
    if (bus.divide_calls != 32u) Fail("hardware divide calls", (uint16_t)bus.divide_calls, 32u);
    if (Read16(&bus, WORKING + 20u) != (uint16_t)-50 || Read16(&bus, WORKING + 26u) != 50u ||
        Read16(&bus, WORKING + 32u) != (uint16_t)-2 || Read16(&bus, WORKING + 92u) != 4u ||
        Read16(&bus, WORKING + 120u) != 49u)
        Fail("working-action copy", Read16(&bus, WORKING + 20u), (uint16_t)-50);
    printf("battle multi-target scaling checks: 11 passed\n");
    free(bus.bytes);
    return 0;
}


