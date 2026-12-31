#include "lufia2/event_script.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    EVENT_TABLE = 0x80e5a4u,
    SCRIPT_BANK = 0x90u,
    SCRIPT_BASE = 0x9000u,
    CALL_FRAMES = 0x7fd466u,
    CALL_DEPTH = 0x7fd4e6u,
};

typedef struct TestBus {
    uint8_t *bytes;
} TestBus;

static uint8_t read_byte(void *context, uint32_t address) {
    return ((TestBus *)context)->bytes[address & 0x00ffffffu];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    ((TestBus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void table_handler(TestBus *bus, uint8_t opcode, uint16_t handler) {
    const uint32_t entry = EVENT_TABLE + 2u * opcode;
    bus->bytes[entry] = (uint8_t)handler;
    bus->bytes[entry + 1u] = (uint8_t)(handler >> 8);
}

static int check(const char *label, int condition) {
    if (condition)
        return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

int main(void) {
    TestBus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes)
        return 2;

    table_handler(&bus, 0x00u, 0xcc42u);
    table_handler(&bus, 0xa9u, 0xd79bu);
    table_handler(&bus, 0xaau, 0xd849u);
    /* Build root -> 13 nested calls. The final synthetic $AA sees a depth
       value with no matching tag, exercising the local no-match return path. */
    for (unsigned level = 0u; level < 13u; ++level) {
        const uint32_t script = (uint32_t)SCRIPT_BANK << 16 |
                                (SCRIPT_BASE + 0x100u * level);
        const uint16_t target = (uint16_t)(0x0100u * (level + 1u));
        bus.bytes[script] = 0xa9u;
        bus.bytes[script + 1u] = 0xffu;
        bus.bytes[script + 2u] = (uint8_t)target;
        bus.bytes[script + 3u] = (uint8_t)(target >> 8);
        bus.bytes[script + 4u] = 0x00u;
    }
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) + SCRIPT_BASE + 0x0d00u] = 0xaau;
    bus.bytes[0x7fd194u] = (uint8_t)SCRIPT_BASE;
    bus.bytes[0x7fd195u] = (uint8_t)(SCRIPT_BASE >> 8);
    bus.bytes[0x7fd196u] = SCRIPT_BANK;
    bus.bytes[CALL_DEPTH + 2u] = 0x77u;
    bus.bytes[0x7fd19au] = 0x35u;
    bus.bytes[0x7fd19bu] = 0xffu;

    Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_BASE;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(&memory, &cpu, NULL, NULL);
    unsigned checks = 0u;
    checks += (unsigned)check("13 nested calls return through the synthetic leaf",
        result.flow == LUFIA2_EXECUTION_RETURNED && result.dispatches == 15u);
    checks += (unsigned)check("13th record begins at frame offset $78",
        bus.bytes[CALL_FRAMES + 0x78u] == 0xd0u);
    checks += (unsigned)check("unmatched return advances past $80 and clears $D4E8",
        bus.bytes[CALL_DEPTH] == 0xfeu && bus.bytes[CALL_DEPTH + 2u] == 0u &&
        cpu.y == 0x8000u);

    free(bus.bytes);
    printf("map logic call-depth overlap checks: %u passed\n", checks);
    return checks == 3u ? 0 : 1;
}
