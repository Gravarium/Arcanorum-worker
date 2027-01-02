#include "lufia2/event_script.h"
#include "lufia2/field.h"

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
    SCROLL_OPCODE = 0x7bu,
    SCROLL_HANDLER = 0xd5afu,
    EVENT_OPCODE_TABLE = 0x80e5a4u,
    EVENT_LIMIT_HANDOFF = 0x80cc3fu,
    EXPECTED_NOP_COUNT = 4096u,
    PRE_SCROLL_NOP_COUNT = 4033u
};

typedef struct TestBus {
    uint8_t *bytes;
} TestBus;

static uint8_t ReadByte(void *context, uint32_t address) {
    TestBus *bus = context;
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

    /* Slot 0 consumes the remaining 4096th unit and ends. Slot 1 is due in
     * the same timer scan, so its first opcode must see the shared total. */
    memset(bus.bytes, 0, BUS_SIZE);
    const uint16_t first_script = 0x9200u;
    const uint16_t second_script = 0xb000u;
    for (unsigned i = 0u; i < EXPECTED_NOP_COUNT - 1u; ++i)
        bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (first_script + i)] = NOP_OPCODE;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) |
              (first_script + EXPECTED_NOP_COUNT - 1u)] = 0x00u;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | second_script] = NOP_OPCODE;
    const uint32_t end_entry = EVENT_OPCODE_TABLE;
    bus.bytes[end_entry] = 0x42u;
    bus.bytes[end_entry + 1u] = 0xccu;
    bus.bytes[handler_entry] = (uint8_t)NOP_HANDLER;
    bus.bytes[handler_entry + 1u] = (uint8_t)(NOP_HANDLER >> 8);
    bus.bytes[0x7fd134u] = (uint8_t)first_script;
    bus.bytes[0x7fd135u] = (uint8_t)(first_script >> 8);
    bus.bytes[0x7fd136u] = SCRIPT_BANK;
    bus.bytes[0x7fd137u] = (uint8_t)second_script;
    bus.bytes[0x7fd138u] = (uint8_t)(second_script >> 8);
    bus.bytes[0x7fd139u] = SCRIPT_BANK;
    bus.bytes[0x7fd18cu] = 0x81u;
    bus.bytes[0x7fd18du] = 0x81u;

    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult shared_result =
        Lufia2FieldEventTimerTick(&memory, &cpu);
    failures |= !Check(shared_result.flow == LUFIA2_EXECUTION_BOUNDARY &&
                       shared_result.pc == EVENT_LIMIT_HANDOFF,
                       "due slots share budget and hand off in slot 1");
    failures |= !Check(cpu.y == (uint16_t)(second_script + 1u) &&
                       bus.bytes[0x00a7u] == 1u,
                       "shared-budget handoff is after slot 1 opcode fetch");
    failures |= !Check(bus.bytes[0x7fd18cu] == 0u &&
                       bus.bytes[0x7fd18du] == 0x80u,
                       "slot 0 ends before slot 1 reaches shared limit");
    failures |= !Check(shared_result.dispatches == EXPECTED_NOP_COUNT,
                       "timer boundary reports completed passes from slot 0");
    failures |= !Check(cpu.stack == 0x1feau,
                       "cross-slot handoff retains six-byte native call frame");

    /* The parent NOP consumes one unit before a $27 fork. The child then has
     * only 4095 successful NOPs left before the shared EventRun reaches 4096. */
    memset(bus.bytes, 0, BUS_SIZE);
    const uint16_t root_script = 0x9000u;
    const uint16_t nested_script = 0xa000u;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | root_script] = NOP_OPCODE;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (root_script + 1u)] = 0x27u;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (root_script + 2u)] = 0xffu;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (root_script + 3u)] = 0x00u;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (root_script + 4u)] = 0x10u;
    for (unsigned i = 0u; i <= EXPECTED_NOP_COUNT - 1u; ++i)
        bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (nested_script + i)] = NOP_OPCODE;
    bus.bytes[handler_entry] = (uint8_t)NOP_HANDLER;
    bus.bytes[handler_entry + 1u] = (uint8_t)(NOP_HANDLER >> 8);
    bus.bytes[EVENT_OPCODE_TABLE + 2u * 0x27u] = 0xe9u;
    bus.bytes[EVENT_OPCODE_TABLE + 2u * 0x27u + 1u] = 0xd6u;
    bus.bytes[0x7fd194u] = (uint8_t)root_script;
    bus.bytes[0x7fd195u] = (uint8_t)(root_script >> 8);
    bus.bytes[0x7fd196u] = SCRIPT_BANK;
    bus.bytes[0x7fd134u] = (uint8_t)root_script;
    bus.bytes[0x7fd135u] = (uint8_t)(root_script >> 8);
    bus.bytes[0x7fd136u] = SCRIPT_BANK;
    bus.bytes[0x7fd18cu] = 0x81u;
    bus.bytes[0x00a7u] = 0u;

    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = root_script;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult fork_result =
        Lufia2FieldRunEventScript(&memory, &cpu, NULL, NULL);
    failures |= !Check(fork_result.flow == LUFIA2_EXECUTION_BOUNDARY &&
                       fork_result.pc == EVENT_LIMIT_HANDOFF,
                       "nested fork uses parent script's remaining budget");
    failures |= !Check(cpu.y == (uint16_t)(nested_script + EXPECTED_NOP_COUNT) &&
                       cpu.x == (uint16_t)(2u * NOP_OPCODE),
                       "nested handoff occurs after the child's limit opcode fetch");
    failures |= !Check(fork_result.dispatches == EXPECTED_NOP_COUNT + 2u,
                       "parent and child dispatches share the run counter");

    /* A completed $7B scroll step precharges 63 units and then receives the
     * common completion unit. Starting at 4033 therefore crosses the cap to
     * 4097, and the next opcode must hand off before its handler runs. The
     * synthetic map marks all four layers inactive so the actual scroll
     * handler can return without layer-stream callbacks. */
    memset(bus.bytes, 0, BUS_SIZE);
    for (unsigned i = 0u; i < PRE_SCROLL_NOP_COUNT; ++i)
        bus.bytes[((uint32_t)SCRIPT_BANK << 16) | (SCRIPT_START + i)] = NOP_OPCODE;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) |
              (SCRIPT_START + PRE_SCROLL_NOP_COUNT)] = SCROLL_OPCODE;
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) |
              (SCRIPT_START + PRE_SCROLL_NOP_COUNT + 1u)] = NOP_OPCODE;
    const uint32_t scroll_entry = EVENT_OPCODE_TABLE + 2u * SCROLL_OPCODE;
    bus.bytes[scroll_entry] = (uint8_t)SCROLL_HANDLER;
    bus.bytes[scroll_entry + 1u] = (uint8_t)(SCROLL_HANDLER >> 8);
    bus.bytes[handler_entry] = (uint8_t)NOP_HANDLER;
    bus.bytes[handler_entry + 1u] = (uint8_t)(NOP_HANDLER >> 8);
    for (unsigned layer = 0u; layer < 4u; ++layer)
        bus.bytes[0x7fd020u + 2u * layer] = 0x80u;

    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult weighted_result =
        Lufia2FieldRunEventScript(&memory, &cpu, NULL, NULL);
    failures |= !Check(weighted_result.flow == LUFIA2_EXECUTION_BOUNDARY &&
                       weighted_result.pc == EVENT_LIMIT_HANDOFF,
                       "weighted scroll overrun hands off at the next opcode");
    failures |= !Check(weighted_result.dispatches == PRE_SCROLL_NOP_COUNT + 2u &&
                       cpu.y == SCRIPT_START + PRE_SCROLL_NOP_COUNT + 2u,
                       "overrun fetches but does not execute the next opcode");
    failures |= !Check(cpu.x == (uint16_t)(2u * NOP_OPCODE) &&
                       cpu.data_bank == SCRIPT_BANK && cpu.stack == 0x1ff0u,
                       "weighted handoff preserves dispatch index and frame");
    if (failures)
        fprintf(stderr, "weighted budget: flow=%u pc=%06x dispatches=%u y=%04x slot=%u timers=%02x/%02x stack=%04x\n",
                (unsigned)weighted_result.flow, (unsigned)weighted_result.pc,
                (unsigned)weighted_result.dispatches, cpu.y,
                bus.bytes[0x00a7u], bus.bytes[0x7fd18cu], bus.bytes[0x7fd18du],
                cpu.stack);

    if (!failures)
        puts("event VM budget boundary: 17 checks passed (exact limit, shared slots, nested fork, weighted scroll overrun)");
    free(bus.bytes);
    return failures ? 1 : 0;
}
