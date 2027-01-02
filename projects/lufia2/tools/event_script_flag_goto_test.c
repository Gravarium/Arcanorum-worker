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
    HANDLER_END = 0xcc42u,
    HANDLER_GOTO_IF_FLAG = 0xcc4au,
    HANDLER_GOTO_IF_NOT_FLAG = 0xcc61u
};

typedef struct TestBus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint16_t multiply_result;
} TestBus;

static uint8_t ReadByte(void *context, uint32_t address) {
    const TestBus *bus = context;
    if ((address & 0xffffu) == 0x4216u)
        return (uint8_t)bus->multiply_result;
    if ((address & 0xffffu) == 0x4217u)
        return (uint8_t)(bus->multiply_result >> 8u);
    return bus->bytes[address & 0x00ffffffu];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if ((address & 0xffffu) == 0x4202u)
        bus->multiply_a = value;
    else if ((address & 0xffffu) == 0x4203u)
        bus->multiply_result = (uint16_t)bus->multiply_a * value;
}

static int RunCase(TestBus *bus, const Lufia2Memory *memory,
                   uint8_t opcode, uint16_t handler, uint8_t operand,
                   unsigned flag,
                   int flag_set) {
    const uint32_t script = ((uint32_t)SCRIPT_BANK << 16) | SCRIPT_START;
    const unsigned resolved_flag = operand >= 0xfbu && flag >= 0xc0u && flag <= 0xdfu
        ? flag - 0xc0u : flag;
    const unsigned flag_byte = resolved_flag >> 3;
    const uint8_t mask = (uint8_t)(1u << (resolved_flag & 7u));
    const int should_goto = opcode == 0x01u ? flag_set : !flag_set;
    memset(bus->bytes + EVENT_FLAGS, 0, 32u);
    memset(bus->bytes + 0x7fd15cu, 0, 40u);
    bus->bytes[script] = 0u;
    bus->bytes[script + 1u] = 0u;
    bus->bytes[script + 2u] = 0u;
    bus->bytes[script + 3u] = 0u;
    bus->bytes[script + 4u] = 0u;
    bus->bytes[script + SCRIPT_TARGET - SCRIPT_START] = 0u;
    bus->bytes[script] = opcode;
    bus->bytes[script + 1u] = operand;
    bus->bytes[script + 2u] = (uint8_t)(SCRIPT_TARGET - SCRIPT_START);
    bus->bytes[script + 3u] = 0u;
    bus->bytes[script + 4u] = 0x00u; /* END immediately after the operand */
    bus->bytes[script + SCRIPT_TARGET - SCRIPT_START] = 0x00u;
    bus->bytes[OPCODE_TABLE + 2u * opcode] = (uint8_t)handler;
    bus->bytes[OPCODE_TABLE + 2u * opcode + 1u] = (uint8_t)(handler >> 8);
    bus->bytes[OPCODE_TABLE] = (uint8_t)HANDLER_END;
    bus->bytes[OPCODE_TABLE + 1u] = (uint8_t)(HANDLER_END >> 8);
    if (flag_set) bus->bytes[EVENT_FLAGS + flag_byte] = mask;
    bus->bytes[EVENT_BASE] = (uint8_t)SCRIPT_START;
    bus->bytes[EVENT_BASE + 1u] = (uint8_t)(SCRIPT_START >> 8);
    bus->bytes[EVENT_BASE_BANK] = SCRIPT_BANK;
    bus->bytes[DP_ACTOR_SLOT] = 0u;
    if (operand >= 0xfbu)
        bus->bytes[0x7fd15cu + 8u * (operand - 0xfbu)] = (uint8_t)flag;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);
    const uint16_t expected_y = (uint16_t)((should_goto ? SCRIPT_TARGET : SCRIPT_START + 4u) + 1u);
    if (!(result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80cc49u && cpu.y == expected_y &&
        bus->bytes[SLOT_TIMERS] == 0u && result.dispatches == 2u)) {
        fprintf(stderr, "  opcode=%02x handler=%04x expectedY=%04x got flow=%u pc=%06x Y=%04x timer=%02x dispatch=%u\n",
                opcode, handler, expected_y, (unsigned)result.flow,
                (unsigned)result.pc, cpu.y, bus->bytes[SLOT_TIMERS], result.dispatches);
        return 0;
    }
    return 1;
}

int main(void) {
    TestBus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    for (unsigned bit = 0u; bit < 8u; ++bit)
        bus.bytes[FLAG_MASK_TABLE + bit] = (uint8_t)(1u << bit);
    unsigned checks = 0u;
    /* $FB-$FF are variable selectors, not literal flag indices. */
    for (unsigned flag = 0u; flag < 0xfbu; ++flag) {
        for (unsigned set = 0u; set < 2u; ++set) {
            if (!RunCase(&bus, &memory, 0x01u, HANDLER_GOTO_IF_FLAG,
                         (uint8_t)flag, flag, (int)set) ||
                !RunCase(&bus, &memory, 0x0cu, HANDLER_GOTO_IF_NOT_FLAG,
                         (uint8_t)flag, flag, (int)set)) {
                fprintf(stderr, "FAIL flag goto: flag=%u state=%u\n", flag, set);
                free(bus.bytes);
                return 1;
            }
            checks += 2u;
        }
    }
    for (unsigned selector = 0xfbu; selector <= 0xffu; ++selector) {
        for (unsigned flag = 0u; flag < 256u; ++flag) {
            for (unsigned set = 0u; set < 2u; ++set) {
                if (!RunCase(&bus, &memory, 0x01u, HANDLER_GOTO_IF_FLAG,
                             (uint8_t)selector, flag, (int)set) ||
                    !RunCase(&bus, &memory, 0x0cu, HANDLER_GOTO_IF_NOT_FLAG,
                             (uint8_t)selector, flag, (int)set)) {
                    fprintf(stderr, "FAIL variable flag goto: selector=%u value=%u state=%u\n",
                            selector, flag, set);
                    free(bus.bytes);
                    return 1;
                }
                checks += 2u;
            }
        }
    }
    printf("event $01/$0C flag-goto checks: %u passed (literal $00-$FA; all byte values for $FB-$FF)\n", checks);
    free(bus.bytes);
    return 0;
}
