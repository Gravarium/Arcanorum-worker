#include "lufia2/event_script.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    SCRIPT_BANK = 0x90u,
    SCRIPT_START = 0x9000u,
    NOP_OPCODE = 0x57u,
    NOP_HANDLER = 0xdb1eu,
    EVENT_OPCODE_TABLE = 0x80e5a4u,
    EVENT_LIMIT_HANDOFF = 0x80cc3fu,
    EXPECTED_NOP_COUNT = 4096u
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
    TestBus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};

    for (unsigned i = 0u; i <= EXPECTED_NOP_COUNT; ++i)
        bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (SCRIPT_START + i)] = NOP_OPCODE;
    const uint32_t handler_entry = EVENT_OPCODE_TABLE + 2u * NOP_OPCODE;
    bus.bytes[handler_entry] = (uint8_t)NOP_HANDLER;
    bus.bytes[handler_entry + 1u] = (uint8_t)(NOP_HANDLER >> 8);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(&memory, &cpu, NULL, NULL);
    int failures = 0;
    failures |= !Check(result.flow == LUFIA2_EXECUTION_BOUNDARY,
                       "budget exhaustion returns a native boundary");
    failures |= !Check(result.pc == EVENT_LIMIT_HANDOFF &&
                       cpu.resume_pc == EVENT_LIMIT_HANDOFF,
                       "budget exhaustion resumes at $80:CC3F");
    failures |= !Check(result.dispatches == EXPECTED_NOP_COUNT + 1u,
                       "4097th opcode is read before the limit handoff");
    failures |= !Check(cpu.y == SCRIPT_START + EXPECTED_NOP_COUNT + 1u,
                       "cursor is after the unexecuted 4097th opcode");
    failures |= !Check(cpu.x == (uint16_t)(2u * NOP_OPCODE),
                       "X retains the doubled NOP table index");
    failures |= !Check(cpu.data_bank == SCRIPT_BANK && cpu.stack == 0x1ff0u,
                       "handoff preserves script bank and stack");

    if (!failures)
        puts("event VM budget boundary: 6 checks passed (4096 NOPs execute; 4097th dispatch hands off)");
    free(bus.bytes);
    return failures ? 1 : 0;
}
