#include "lufia2/event_script.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    EVENT_TABLE = 0x80e5a4u,
    SCRIPT_BANK = 0x90u,
    ROOT_SCRIPT = 0x9000u,
    CALLEE_SCRIPT = 0x9100u,
    SLOT_VARIABLES = 0x7fd15cu,
    EVENT_CONDITION = 0x7fd19au,
    CALL_FRAME = 0x7fd466u,
    CALL_DEPTH = 0x7fd4e6u,
    VARIABLE_LOG_CAPACITY = 64u,
};

typedef struct TestBus {
    uint8_t *bytes;
    uint32_t variable_addresses[VARIABLE_LOG_CAPACITY];
    uint8_t variable_values[VARIABLE_LOG_CAPACITY];
    unsigned variable_writes;
} TestBus;

static uint8_t read_byte(void *context, uint32_t address) {
    return ((TestBus *)context)->bytes[address & 0x00ffffffu];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if (address >= SLOT_VARIABLES && address < SLOT_VARIABLES + 32u &&
        bus->variable_writes < VARIABLE_LOG_CAPACITY) {
        const unsigned at = bus->variable_writes++;
        bus->variable_addresses[at] = address;
        bus->variable_values[at] = value;
    }
}

static int check(const char *label, int condition) {
    if (condition)
        return 1;
    fprintf(stderr, "FAIL %s\n", label);
    return 0;
}

static void table_handler(TestBus *bus, uint8_t opcode, uint16_t handler) {
    const uint32_t entry = EVENT_TABLE + 2u * opcode;
    bus->bytes[entry] = (uint8_t)handler;
    bus->bytes[entry + 1u] = (uint8_t)(handler >> 8);
}

static int saw_variable_write(const TestBus *bus, uint32_t address,
                              uint8_t value) {
    for (unsigned i = 0u; i < bus->variable_writes; ++i)
        if (bus->variable_addresses[i] == address &&
            bus->variable_values[i] == value)
            return 1;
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

    const uint8_t root[] = {0xa9u, 0xfeu, 0x55u, 0xfcu, 0xffu,
                            0x00u, 0x01u, 0x00u};
    memcpy(bus.bytes + ((uint32_t)SCRIPT_BANK << 16) + ROOT_SCRIPT,
           root, sizeof(root));
    bus.bytes[((uint32_t)SCRIPT_BANK << 16) + CALLEE_SCRIPT] = 0xaau;
    bus.bytes[0x7fd194u] = (uint8_t)ROOT_SCRIPT;
    bus.bytes[0x7fd195u] = (uint8_t)(ROOT_SCRIPT >> 8);
    bus.bytes[0x7fd196u] = SCRIPT_BANK;
    bus.bytes[SLOT_VARIABLES] = 0x11u;
    bus.bytes[SLOT_VARIABLES + 8u] = 0x22u;
    bus.bytes[SLOT_VARIABLES + 16u] = 0x33u;
    bus.bytes[SLOT_VARIABLES + 24u] = 0x44u;
    bus.bytes[EVENT_CONDITION] = 0x83u;
    bus.bytes[EVENT_CONDITION + 1u] = 0xa5u;

    Lufia2Memory memory = {read_byte, write_byte, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.stack = 0x1ff0u;
    cpu.y = ROOT_SCRIPT;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result =
        Lufia2FieldRunEventScript(&memory, &cpu, NULL, NULL);
    unsigned checks = 0u;
    checks += (unsigned)check("call returns through callee AA and root END",
        result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80cc49u &&
        result.dispatches == 3u);
    checks += (unsigned)check("root cursor and bank resume after call operands",
        cpu.y == ROOT_SCRIPT + 8u && cpu.data_bank == SCRIPT_BANK);
    checks += (unsigned)check("caller four local variables restored",
        bus.bytes[SLOT_VARIABLES] == 0x11u &&
        bus.bytes[SLOT_VARIABLES + 8u] == 0x22u &&
        bus.bytes[SLOT_VARIABLES + 16u] == 0x33u &&
        bus.bytes[SLOT_VARIABLES + 24u] == 0x44u);
    checks += (unsigned)check("condition bytes and depth restored",
        bus.bytes[EVENT_CONDITION] == 0x83u &&
        bus.bytes[EVENT_CONDITION + 1u] == 0xa5u &&
        bus.bytes[CALL_DEPTH] == 0u && bus.bytes[CALL_FRAME] == 0u);
    checks += (unsigned)check("call frame saved return pointer and bank",
        bus.bytes[CALL_FRAME + 1u] == 0x07u &&
        bus.bytes[CALL_FRAME + 2u] == 0x90u &&
        bus.bytes[CALL_FRAME + 3u] == SCRIPT_BANK);
    checks += (unsigned)check("FC-FE arguments substitute caller locals and literal",
        saw_variable_write(&bus, SLOT_VARIABLES + 8u, 0x44u) &&
        saw_variable_write(&bus, SLOT_VARIABLES + 16u, 0x55u) &&
        saw_variable_write(&bus, SLOT_VARIABLES + 24u, 0x22u));
    checks += (unsigned)check("stack returns to entry depth", cpu.stack == 0x1ff0u);

    free(bus.bytes);
    printf("map logic call/return checks: %u passed\n", checks);
    return checks == 7u ? 0 : 1;
}
