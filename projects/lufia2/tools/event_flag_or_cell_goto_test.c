#include "lufia2/event_script.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    SCRIPT_BANK = 0x90u,
    SCRIPT_START = 0x9000u,
    SCRIPT_TARGET = 0x9020u,
    EVENT_BASE = 0x7fd194u,
    EVENT_BASE_BANK = 0x7fd196u,
    EVENT_FLAGS = 0x7fd100u,
    SLOT_TIMERS = 0x7fd18cu,
    DP_ACTOR_SLOT = 0x00a7u,
    OPCODE_TABLE = 0x80e5a4u,
    FLAG_MASK_TABLE = 0x80be45u,
    HANDLER_FLAG_OR_CELL = 0xe3a0u,
    HANDLER_END = 0xcc42u
};

typedef struct TestBus {
    uint8_t *bytes;
} TestBus;

static uint8_t ReadByte(void *context, uint32_t address) {
    const TestBus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int Check(int condition, const char *label) {
    if (condition) return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

int main(void) {
    TestBus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};

    /* $14: flag/value operand 0, relative target $20; END at that target. */
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | SCRIPT_START] = 0x14u;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (SCRIPT_START + 1u)] = 0x00u;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (SCRIPT_START + 2u)] = 0x20u;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (SCRIPT_START + 3u)] = 0x00u;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | SCRIPT_TARGET] = 0x00u;
    bus.bytes[OPCODE_TABLE + 2u * 0x14u] = (uint8_t)HANDLER_FLAG_OR_CELL;
    bus.bytes[OPCODE_TABLE + 2u * 0x14u + 1u] = (uint8_t)(HANDLER_FLAG_OR_CELL >> 8);
    bus.bytes[OPCODE_TABLE] = (uint8_t)HANDLER_END;
    bus.bytes[OPCODE_TABLE + 1u] = (uint8_t)(HANDLER_END >> 8);
    bus.bytes[FLAG_MASK_TABLE] = 0x01u;
    bus.bytes[EVENT_FLAGS] = 0x01u;
    bus.bytes[EVENT_BASE] = (uint8_t)SCRIPT_START;
    bus.bytes[EVENT_BASE + 1u] = (uint8_t)(SCRIPT_START >> 8);
    bus.bytes[EVENT_BASE_BANK] = SCRIPT_BANK;
    bus.bytes[DP_ACTOR_SLOT] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(&memory, &cpu, NULL, NULL);

    int failures = 0;
    failures |= !Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                       result.pc == 0x80cc49u,
                       "set script flag takes the relative-goto path");
    failures |= !Check(cpu.y == SCRIPT_TARGET + 1u,
                       "relative target runs END without evaluating cell operands");
    failures |= !Check(bus.bytes[SLOT_TIMERS] == 0u && result.dispatches == 2u,
                       "target END disarms the current slot after two opcodes");
    if (failures)
        fprintf(stderr, "event $14: flow=%u pc=%06x dispatches=%u y=%04x timer=%02x\n",
                (unsigned)result.flow, (unsigned)result.pc,
                (unsigned)result.dispatches, cpu.y, bus.bytes[SLOT_TIMERS]);
    else
        puts("event $14 flag-or-cell checks: 3 passed (set flag takes relative goto)");
    free(bus.bytes);
    return failures ? 1 : 0;
}
