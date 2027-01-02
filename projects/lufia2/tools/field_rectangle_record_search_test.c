#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, RECORDS = 0x7ef000, RECORD_LIST = 0x0100,
       RECT_STRIDE = 0x54 };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void Prepare(Bus *bus, Lufia2CpuState *cpu, uint8_t x, uint8_t y) {
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x83u; cpu->data_bank = 0x7eu; cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u; cpu->index_is_8_bit = 0u;
    cpu->x = 0u; cpu->y = RECT_STRIDE;
    bus->bytes[RECORDS] = (uint8_t)RECORD_LIST;
    bus->bytes[RECORDS + 1u] = 0u;
    const uint32_t r0 = RECORDS + RECORD_LIST;
    bus->bytes[r0] = 1u; bus->bytes[r0 + 1u] = 3u; bus->bytes[r0 + 2u] = 4u;
    bus->bytes[r0 + 3u] = 8u; bus->bytes[r0 + 4u] = 10u;
    const uint32_t r1 = r0 + RECT_STRIDE;
    bus->bytes[r1] = 2u; bus->bytes[r1 + 1u] = 12u; bus->bytes[r1 + 2u] = 2u;
    bus->bytes[r1 + 3u] = 20u; bus->bytes[r1 + 4u] = 8u;
    bus->bytes[r1 + RECT_STRIDE] = 0xffu;
    bus->bytes[0x8fu] = x; bus->bytes[0x91u] = y;
}
static int Case(uint8_t x, uint8_t y, uint8_t expected_carry,
                uint16_t expected_x, uint8_t early_sentinel) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    Prepare(&bus, &cpu, x, y);
    if (early_sentinel) bus.bytes[RECORDS + RECORD_LIST] = 0xffu;
    const Lufia2ExecutionResult result = Lufia2FieldFindRectangleRecord(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x83b8beu &&
        cpu.carry == expected_carry && cpu.x == expected_x && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x83u;
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned passed = 0u;
    passed += (unsigned)Case(3u, 4u, 1u, RECORD_LIST, 0u);  /* inclusive top-left */
    passed += (unsigned)Case(7u, 9u, 1u, RECORD_LIST, 0u);  /* inside */
    passed += (unsigned)Case(8u, 5u, 0u, (uint16_t)(RECORD_LIST + 2u * RECT_STRIDE), 0u);
    passed += (unsigned)Case(5u, 10u, 0u, (uint16_t)(RECORD_LIST + 2u * RECT_STRIDE), 0u);
    passed += (unsigned)Case(13u, 3u, 1u, (uint16_t)(RECORD_LIST + RECT_STRIDE), 0u);
    passed += (unsigned)Case(100u, 100u, 0u, RECORD_LIST, 1u);
    if (passed != 6u) {
        fprintf(stderr, "FAIL rectangle record search cases: %u/6 passed\n", passed);
        return 1;
    }
    puts("rectangle record search checks: 6 passed (inclusive lower, exclusive upper, $54 stride, sentinel miss)");
    return 0;
}
