#include "lufia2/event_script.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1u << 24,
    SCRIPT_BANK = 0x90u,
    SCRIPT_START = 0x9000u,
    OPCODE_TABLE = 0x80e5a4u,
    SCREEN_EFFECTS = 0x7e1261u,
    STAIR_RESET = 0x7fd0bfu,
    DP_B8_FLAG = 0x7e0072u,
    STORED_E316 = 0x7fe316u,
    HANDLER_79 = 0xd5a5u,
    HANDLER_86 = 0xdb11u,
    HANDLER_A2 = 0xcfb7u,
    HANDLER_AB = 0xd8c8u,
    HANDLER_B5 = 0xdbca,
    HANDLER_B8 = 0xd5e4u,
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
    bus->bytes[CanonicalAddress(address)] = (uint8_t)value;
    bus->bytes[CanonicalAddress(address + 1u)] = (uint8_t)(value >> 8u);
}

static int RunCase(TestBus *bus, const Lufia2Memory *memory, uint8_t opcode,
                   uint8_t input) {
    uint16_t handler;
    uint16_t expected_y = SCRIPT_START + 2u;
    switch (opcode) {
    case 0x79u: handler = HANDLER_79; expected_y = SCRIPT_START + 3u; break;
    case 0xabu: handler = HANDLER_AB; break;
    case 0xb5u: handler = HANDLER_B5; break;
    default: handler = HANDLER_B8; break;
    }

    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_START] = opcode;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 1u)] =
        opcode == 0x79u ? input : 0u;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) |
               (SCRIPT_START + (opcode == 0x79u ? 2u : 1u))] = 0u;
    WriteWord(bus, OPCODE_TABLE + 2u * opcode, handler);

    bus->bytes[SCREEN_EFFECTS] = input;
    bus->bytes[SCREEN_EFFECTS - 1u] = 0x5au;
    bus->bytes[SCREEN_EFFECTS + 1u] = 0xa5u;
    bus->bytes[STAIR_RESET] = input;
    bus->bytes[STAIR_RESET - 1u] = 0x3cu;
    bus->bytes[STAIR_RESET + 1u] = 0xc3u;
    bus->bytes[DP_B8_FLAG] = input;
    bus->bytes[DP_B8_FLAG - 1u] = 0x69u;
    bus->bytes[DP_B8_FLAG + 1u] = 0x96u;
    bus->bytes[STORED_E316] = 0x44u;
    bus->bytes[STORED_E316 - 1u] = 0x11u;
    bus->bytes[STORED_E316 + 1u] = 0x22u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(memory, &cpu, NULL, NULL);

    const uint8_t expected_screen = opcode == 0xb5u
        ? (uint8_t)(input & (uint8_t)~0x08u) : input;
    const uint8_t expected_b8 = opcode == 0xb8u
        ? (uint8_t)(input | 0x01u) : input;
    const uint8_t expected_stair = opcode == 0xabu ? 0xffu : input;
    const uint8_t expected_store = opcode == 0x79u ? input : 0x44u;
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80cc49u ||
        result.dispatches != 2u || cpu.y != expected_y || cpu.stack != 0x1ff0u ||
        bus->bytes[SCREEN_EFFECTS] != expected_screen ||
        bus->bytes[DP_B8_FLAG] != expected_b8 ||
        bus->bytes[STAIR_RESET] != expected_stair ||
        bus->bytes[STORED_E316] != expected_store ||
        bus->bytes[SCREEN_EFFECTS - 1u] != 0x5au ||
        bus->bytes[SCREEN_EFFECTS + 1u] != 0xa5u ||
        bus->bytes[STAIR_RESET - 1u] != 0x3cu ||
        bus->bytes[STAIR_RESET + 1u] != 0xc3u ||
        bus->bytes[DP_B8_FLAG - 1u] != 0x69u ||
        bus->bytes[DP_B8_FLAG + 1u] != 0x96u ||
        bus->bytes[STORED_E316 - 1u] != 0x11u ||
        bus->bytes[STORED_E316 + 1u] != 0x22u) {
        fprintf(stderr,
                "opcode $%02X input=$%02X result flow=%u pc=$%06X Y=$%04X screen=$%02X stair=$%02X dp=$%02X e316=$%02X\n",
                opcode, input, (unsigned)result.flow, result.pc, cpu.y,
                bus->bytes[SCREEN_EFFECTS], bus->bytes[STAIR_RESET],
                bus->bytes[DP_B8_FLAG], bus->bytes[STORED_E316]);
        return 0;
    }
    return 1;
}

int main(void) {
    TestBus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    WriteWord(&bus, OPCODE_TABLE, HANDLER_END);
    static const uint8_t opcodes[] = {0x79u, 0xabu, 0xb5u, 0xb8u};
    unsigned checks = 0u;
    for (unsigned opcode_index = 0u;
         opcode_index < sizeof(opcodes) / sizeof(opcodes[0]); ++opcode_index) {
        for (unsigned input = 0u; input <= 0xffu; ++input) {
            if (!RunCase(&bus, &memory, opcodes[opcode_index], (uint8_t)input)) {
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    printf("event small-state opcode checks: %u passed (all byte inputs for $79/$AB/$B5/$B8)\n",
           checks);
    free(bus.bytes);
    return 0;
}
