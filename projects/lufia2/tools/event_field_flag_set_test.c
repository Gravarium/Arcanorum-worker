#include "lufia2/event_script.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1u << 24,
    SCRIPT_BANK = 0x90u,
    SCRIPT_START = 0x9000u,
    FIELD_FLAGS = 0x7e05b5u,
    RELOAD_FLAGS = 0x7e05b3u,
    OPCODE_TABLE = 0x80e5a4u,
    HANDLER_86 = 0xdb11u,
    HANDLER_A2 = 0xcfb7u,
    HANDLER_END = 0xcc42u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint32_t CanonicalAddress(uint32_t address) {
    address &= 0x00ffffffu;
    const uint32_t bank = address >> 16u;
    const uint32_t offset = address & 0xffffu;
    if ((bank <= 0x3fu || (bank >= 0x80u && bank <= 0xbfu)) &&
        offset < 0x2000u)
        return 0x7e0000u | offset;
    return address;
}

static uint8_t ReadByte(void *context, uint32_t address) {
    const TestBus *bus = context;
    return bus->bytes[CanonicalAddress(address)];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[CanonicalAddress(address)] = value;
}

static void WriteWord(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8u);
}

static int RunCase(TestBus *bus, const Lufia2Memory *memory, uint8_t opcode,
                   uint8_t old_field, uint8_t old_reload) {
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_START] = opcode;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 1u)] = 0x00u;
    bus->bytes[FIELD_FLAGS] = old_field;
    bus->bytes[RELOAD_FLAGS] = old_reload;
    bus->bytes[FIELD_FLAGS - 1u] = 0x5au;
    bus->bytes[FIELD_FLAGS + 1u] = 0xa5u;
    bus->bytes[0x00a7u] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);
    const uint8_t expected_field = opcode == 0x86u
        ? (uint8_t)(old_field | 0x80u) : (uint8_t)(old_field | 0x20u);
    const uint8_t expected_reload = opcode == 0x86u
        ? (uint8_t)(old_reload | 0x08u) : old_reload;
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80cc49u ||
        result.dispatches != 2u || cpu.y != SCRIPT_START + 2u ||
        cpu.stack != 0x1ff0u || bus->bytes[FIELD_FLAGS] != expected_field ||
        bus->bytes[RELOAD_FLAGS] != expected_reload ||
        bus->bytes[FIELD_FLAGS - 1u] != 0x5au ||
        bus->bytes[FIELD_FLAGS + 1u] != 0xa5u) {
        fprintf(stderr,
                "opcode $%02X field=$%02X reload=$%02X -> field=$%02X reload=$%02X expected=$%02X/$%02X flow=%u pc=$%06X Y=$%04X S=$%04X\n",
                opcode, old_field, old_reload, bus->bytes[FIELD_FLAGS],
                bus->bytes[RELOAD_FLAGS], expected_field, expected_reload,
                (unsigned)result.flow, result.pc, cpu.y, cpu.stack);
        return 0;
    }
    return 1;
}

int main(void) {
    TestBus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    WriteWord(&bus, OPCODE_TABLE, HANDLER_END);
    WriteWord(&bus, OPCODE_TABLE + 2u * 0x86u, HANDLER_86);
    WriteWord(&bus, OPCODE_TABLE + 2u * 0xa2u, HANDLER_A2);
    bus.bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 1u)] = 0x00u;

    static const uint8_t reload_patterns[] = {0x00u, 0x55u, 0xaau, 0xffu};
    unsigned checks = 0u;
    for (unsigned value = 0u; value <= 0xffu; ++value) {
        for (unsigned pattern = 0u;
             pattern < sizeof(reload_patterns) / sizeof(reload_patterns[0]);
             ++pattern) {
            if (!RunCase(&bus, &memory, 0x86u, (uint8_t)value,
                         reload_patterns[pattern]) ||
                !RunCase(&bus, &memory, 0xa2u, (uint8_t)value,
                         reload_patterns[pattern])) {
                free(bus.bytes);
                return 1;
            }
            checks += 2u;
        }
    }
    printf("event field-flag set checks: %u passed (all 256 field-flag bytes, four reload patterns, $86/$A2)\n",
           checks);
    free(bus.bytes);
    return 0;
}
