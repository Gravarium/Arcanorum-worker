#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, RECORDS = 0x7ef000,
       EVENT_BASE = 0x7fd194, EVENT_BASE_BANK = 0x7fd196,
       EVENT_SLOT_TIMERS = 0x7fd18c, EVENT_SLOT_POINTERS = 0x7fd134,
       EVENT_SLOT_X = 0x7fd17c, EVENT_SLOT_Y = 0x7fd184,
       EVENT_SLOT_VARIABLES = 0x7fd15c, EVENT_SLOT_BITS = 0x7fd14c,
       EVENT_BASE_VALUE = 0x9234, EVENT_LIST = 0x9334, EVENT_BODY = 0x9434,
       SCRIPT_BANK = 0x92 };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}
static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}
static void Prepare(Bus *bus, Lufia2CpuState *cpu, uint8_t matching) {
    for (unsigned i = 0u; i < 0x100u; ++i)
        bus->bytes[RECORDS + i] = 0u;
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x80u; cpu->data_bank = 0x7eu; cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u; cpu->index_is_8_bit = 0u;
    Write16(bus, RECORDS, 0x0100u);
    bus->bytes[RECORDS + 0x0100u] = 0x07u;
    bus->bytes[RECORDS + 0x0101u] = 1u;
    bus->bytes[RECORDS + 0x0102u] = 1u;
    bus->bytes[RECORDS + 0x0103u] = matching ? 2u : 7u;
    bus->bytes[RECORDS + 0x0104u] = matching ? 5u : 1u;
    bus->bytes[RECORDS + 0x0105u] = matching ? 6u : 1u;
    bus->bytes[RECORDS + 0x0106u] = 0xffu;
    Write16(bus, EVENT_BASE, EVENT_BASE_VALUE);
    bus->bytes[EVENT_BASE_BANK] = SCRIPT_BANK;
    Write16(bus, (SCRIPT_BANK << 16) | EVENT_BASE_VALUE, 0x0100u);
    bus->bytes[(SCRIPT_BANK << 16) | EVENT_LIST] = 2u;
    Write16(bus, (SCRIPT_BANK << 16) | (EVENT_LIST + 1u), 0x0200u);
    cpu->x = 0u; cpu->y = 0u;
    bus->bytes[DP_PROBE_X] = 5u;
    bus->bytes[DP_PROBE_Y] = 6u;
}
static int RunMatch(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    Prepare(&bus, &cpu, 1u);
    const Lufia2ExecutionResult result = Lufia2FieldStartEventAtProbe(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80e816u &&
        bus.bytes[EVENT_SLOT_TIMERS] == 0x81u &&
        Read16(&bus, EVENT_SLOT_POINTERS) == EVENT_BODY &&
        bus.bytes[EVENT_SLOT_POINTERS + 2u] == SCRIPT_BANK &&
        bus.bytes[EVENT_SLOT_X] == 5u && bus.bytes[EVENT_SLOT_Y] == 6u &&
        bus.bytes[EVENT_SLOT_VARIABLES] == 2u && bus.bytes[EVENT_SLOT_BITS] == 0u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu && cpu.program_bank == 0x80u;
    free(bus.bytes);
    return ok;
}
static int RunMiss(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    Prepare(&bus, &cpu, 0u);
    const Lufia2ExecutionResult result = Lufia2FieldStartEventAtProbe(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80e816u &&
        bus.bytes[EVENT_SLOT_TIMERS] == 0u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu && cpu.program_bank == 0x80u;
    free(bus.bytes);
    return ok;
}
static int RunPositionEvent(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    Prepare(&bus, &cpu, 0u);
    bus.bytes[(SCRIPT_BANK << 16) | EVENT_LIST] = 3u;
    bus.bytes[DP_PROBE_X] = 9u;
    bus.bytes[DP_PROBE_Y] = 11u;
    const Lufia2ExecutionResult result = Lufia2FieldStartPositionEvent(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80e7f9u &&
        bus.bytes[EVENT_SLOT_TIMERS] == 0x81u &&
        Read16(&bus, EVENT_SLOT_POINTERS) == EVENT_BODY &&
        bus.bytes[EVENT_SLOT_POINTERS + 2u] == SCRIPT_BANK &&
        bus.bytes[EVENT_SLOT_X] == 9u && bus.bytes[EVENT_SLOT_Y] == 11u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu && cpu.program_bank == 0x80u;
    free(bus.bytes);
    return ok;
}
int main(void) {
    const unsigned passed = (unsigned)RunMatch() + (unsigned)RunMiss() +
        (unsigned)RunPositionEvent();
    if (passed != 3u) {
        fprintf(stderr, "FAIL event trigger cases: %u/3 passed\n", passed);
        return 1;
    }
    puts("field event trigger checks: 3 passed (point match/miss, position event slot and probe coordinates)");
    return 0;
}
