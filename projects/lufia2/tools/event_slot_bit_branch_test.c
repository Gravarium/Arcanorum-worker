#include "lufia2/event_script.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    SCRIPT_BANK = 0x90u,
    SCRIPT_START = 0x9000u,
    FIRST_TARGET = 0x9020u,
    SECOND_TARGET = 0x9030u,
    EVENT_BASE = 0x7fd194u,
    EVENT_BASE_BANK = 0x7fd196u,
    SLOT_BITS = 0x7fd14cu,
    SLOT_TIMERS = 0x7fd18cu,
    DP_ACTOR_SLOT = 0x00a7u,
    OPCODE_TABLE = 0x80e5a4u,
    HANDLER_END = 0xcc42u,
    HANDLER_19 = 0xe4ebu,
    HANDLER_1E = 0xe4d8u,
    HANDLER_2B = 0xe4f9u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint8_t ReadByte(void *context, uint32_t address) {
    const TestBus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static void WriteWord(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8u);
}

static int RunCase(TestBus *bus, const Lufia2Memory *memory,
                   uint8_t opcode, uint8_t slot_bits, uint16_t expected_y) {
    memset(bus->bytes, 0, BUS_SIZE);
    uint16_t handler = 0u;
    switch (opcode) {
    case 0x19u: handler = HANDLER_19; break;
    case 0x1eu: handler = HANDLER_1E; break;
    default: handler = HANDLER_2B; break;
    }

    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_START] = opcode;
    WriteWord(bus, ((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 1u),
              FIRST_TARGET - SCRIPT_START);
    if (opcode == 0x1eu) {
        WriteWord(bus, ((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 3u),
                  SECOND_TARGET - SCRIPT_START);
        bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 5u)] = 0u;
    } else {
        bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 3u)] = 0u;
    }
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | FIRST_TARGET] = 0u;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | SECOND_TARGET] = 0u;
    WriteWord(bus, OPCODE_TABLE + 2u * opcode, handler);
    WriteWord(bus, OPCODE_TABLE, HANDLER_END);
    bus->bytes[EVENT_BASE] = (uint8_t)SCRIPT_START;
    bus->bytes[EVENT_BASE + 1u] = (uint8_t)(SCRIPT_START >> 8u);
    bus->bytes[EVENT_BASE_BANK] = SCRIPT_BANK;
    bus->bytes[SLOT_BITS] = slot_bits;
    bus->bytes[DP_ACTOR_SLOT] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80cc49u ||
        cpu.y != expected_y || result.dispatches != 2u ||
        bus->bytes[SLOT_TIMERS] != 0u || cpu.stack != 0x1ff0u) {
        fprintf(stderr,
                "opcode $%02X bits=$%02X: flow=%u pc=$%06X Y=$%04X dispatches=%u timer=$%02X S=$%04X expectedY=$%04X\n",
                opcode, slot_bits, (unsigned)result.flow, result.pc, cpu.y,
                (unsigned)result.dispatches, bus->bytes[SLOT_TIMERS], cpu.stack,
                expected_y);
        return 0;
    }
    return 1;
}

int main(void) {
    TestBus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    unsigned checks = 0u;
    int failures = 0;
    for (unsigned bits = 0u; bits < 4u; ++bits) {
        const uint8_t slot_bits = (uint8_t)((bits & 1u) | ((bits & 2u) << 6u));
        const uint16_t y19 = (slot_bits & 0x80u) ? SCRIPT_START + 4u
                                                  : FIRST_TARGET + 1u;
        const uint16_t y1e = (slot_bits & 0x01u)
            ? ((slot_bits & 0x80u) ? SCRIPT_START + 6u : SECOND_TARGET + 1u)
            : FIRST_TARGET + 1u;
        const uint16_t y2b = ((slot_bits & 0x01u) && !(slot_bits & 0x80u))
            ? SCRIPT_START + 4u : FIRST_TARGET + 1u;
        failures |= !RunCase(&bus, &memory, 0x19u, slot_bits, y19);
        failures |= !RunCase(&bus, &memory, 0x1eu, slot_bits, y1e);
        failures |= !RunCase(&bus, &memory, 0x2bu, slot_bits, y2b);
        checks += 3u;
    }
    if (!failures)
        printf("event slot-bit branch checks: %u passed (12 opcode/bit combinations)\n",
               checks);
    free(bus.bytes);
    return failures ? 1 : 0;
}
