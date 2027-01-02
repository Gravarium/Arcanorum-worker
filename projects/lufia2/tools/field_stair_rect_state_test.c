#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1u << 24,
    RECORDS = 0x7ef000u,
    STAIR_LIST = 0x0100u,
    SLOPE_LIST = 0x0200u,
    RECORD_ID = 3u,
    MIN_X = 2u,
    MIN_Y = 4u,
    MAX_X = 8u,
    MAX_Y = 7u,
    PROBE_X = 0x008fu,
    PROBE_Y = 0x0091u,
    FACING = 0x7e0692u,
    FIELD_FLAGS = 0x7e05b5u,
    PENDING_X = 0x7e05bdu,
    PENDING_Y = 0x7e05beu,
    PENDING_FACING = 0x7e05bfu,
    STAIR_STATE = 0x7fd0bfu
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8u);
}

static void Prepare(Bus *bus, Lufia2CpuState *cpu, uint8_t state,
                    uint8_t y, uint8_t x, int stair, uint8_t stair_gate) {
    const uint16_t record = stair ? STAIR_LIST : SLOPE_LIST;
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x83u;
    cpu->data_bank = 0x7eu;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    bus->bytes[PROBE_X] = x;
    bus->bytes[PROBE_Y] = y;
    bus->bytes[FACING] = 2u;
    bus->bytes[FIELD_FLAGS] = 0x04u;
    bus->bytes[PENDING_X] = 0xaau;
    bus->bytes[PENDING_Y] = 0xbbu;
    bus->bytes[PENDING_FACING] = 0xccu;
    bus->bytes[STAIR_STATE] = state;

    Write16(bus, RECORDS + 2u, STAIR_LIST);
    Write16(bus, RECORDS + 10u, SLOPE_LIST);
    bus->bytes[RECORDS + STAIR_LIST] = 0xffu;
    bus->bytes[RECORDS + SLOPE_LIST + 5u] = 0xffu;
    if (stair) {
        bus->bytes[RECORDS + STAIR_LIST] = RECORD_ID;
        bus->bytes[RECORDS + STAIR_LIST + 14u] = stair_gate;
    } else {
        bus->bytes[RECORDS + SLOPE_LIST] = RECORD_ID;
    }
    bus->bytes[RECORDS + record + 1u] = MIN_X;
    bus->bytes[RECORDS + record + 2u] = MIN_Y;
    bus->bytes[RECORDS + record + 3u] = MAX_X;
    bus->bytes[RECORDS + record + 4u] = MAX_Y;
}

static int Case(const char *name, uint8_t state, uint8_t y, uint8_t x,
                int stair, uint8_t stair_gate, uint8_t expected_state,
                uint8_t expected_x, uint8_t expected_y,
                uint8_t expected_facing, uint8_t expected_flags,
                uint32_t expected_pc) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    Prepare(&bus, &cpu, state, y, x, stair, stair_gate);
    const Lufia2ExecutionResult result = Lufia2FieldStairRects(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == expected_pc && bus.bytes[STAIR_STATE] == expected_state &&
        bus.bytes[PENDING_X] == expected_x &&
        bus.bytes[PENDING_Y] == expected_y &&
        bus.bytes[PENDING_FACING] == expected_facing &&
        (bus.bytes[FIELD_FLAGS] & 0x20u) == expected_flags &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x83u;
    if (!ok) {
        fprintf(stderr,
                "%s: state $%02X->$%02X pos=$%02X/$%02X face=$%02X flags=$%02X flow=%u pc=$%06X S=$%04X\n",
                name, state, bus.bytes[STAIR_STATE], bus.bytes[PENDING_X],
                bus.bytes[PENDING_Y], bus.bytes[PENDING_FACING],
                bus.bytes[FIELD_FLAGS], (unsigned)result.flow, result.pc,
                cpu.stack);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned passed = 0u;
    passed += (unsigned)Case("initial lower edge", 0xffu, MIN_Y, 3u, 0, 0u,
        RECORD_ID, 0xaau, 0xbbu, 0xccu, 0u, 0x83b710u);
    passed += (unsigned)Case("upper edge publishes", RECORD_ID,
        (uint8_t)(MAX_Y - 1u), 3u, 0, 0u, 0x80u | RECORD_ID,
        MIN_X, MAX_Y, 2u, 0x20u, 0x83b710u);
    passed += (unsigned)Case("lower edge publishes", 0x80u | RECORD_ID,
        MIN_Y, 3u, 0, 0u, RECORD_ID, MIN_X, MIN_Y, 2u,
        0x20u, 0x83b710u);
    passed += (unsigned)Case("record mismatch resets latch", 0x84u,
        (uint8_t)(MAX_Y - 1u), 3u, 0, 0u, 0x80u | RECORD_ID,
        0xaau, 0xbbu, 0xccu, 0u, 0x83b710u);
    passed += (unsigned)Case("non-edge keeps latch", RECORD_ID, 5u, 3u,
        0, 0u, RECORD_ID, 0xaau, 0xbbu, 0xccu, 0u, 0x83b710u);
    passed += (unsigned)Case("outside rectangle", RECORD_ID, MIN_Y, 9u,
        0, 0u, RECORD_ID, 0xaau, 0xbbu, 0xccu, 0u, 0x83b684u);
    passed += (unsigned)Case("stair record gate closed", RECORD_ID,
        (uint8_t)(MAX_Y - 1u), 3u, 1, 0u, RECORD_ID,
        0xaau, 0xbbu, 0xccu, 0u, 0x83b710u);
    passed += (unsigned)Case("stair record gate open", RECORD_ID,
        (uint8_t)(MAX_Y - 1u), 3u, 1, 1u, 0x80u | RECORD_ID,
        MIN_X, MAX_Y, 2u, 0x20u, 0x83b710u);

    if (passed != 8u) {
        fprintf(stderr, "stair rectangle state checks: %u/8 passed\n", passed);
        return 1;
    }
    puts("stair rectangle state checks: 8 passed (record ID, phase bit, endpoints, facing, stair gate)");
    return 0;
}
