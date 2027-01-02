#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, CONDITION_TABLE = 0x91b8b5,
       SCRIPT_TABLE = 0x8f8000, SCRIPT_BANKS = 0x8f8002,
       EVENT_CALL_DEPTH = 0x7fd4e6 };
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
static int RunCase(uint16_t script_offset, uint8_t script_bank,
                   uint16_t expected_script_base, uint8_t expected_base_bank) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 0u; cpu.index_is_8_bit = 0u;
    bus.bytes[0x7e0000u + WRAM_FIELD_MAP_ID] = 2u;
    Write16(&bus, CONDITION_TABLE + 4u, 0x0320u);
    Write16(&bus, SCRIPT_TABLE + 6u, script_offset);
    bus.bytes[SCRIPT_BANKS + 6u] = script_bank;
    bus.bytes[EVENT_CALL_DEPTH] = 0x6bu;
    for (unsigned i = 0u; i < WRAM_FIELD_EVENT_CALL_RECORDS_COUNT * 4u; ++i)
        bus.bytes[WRAM_FIELD_EVENT_CALL_RECORDS + i] = 0xa5u;
    const Lufia2ExecutionResult result = Lufia2FieldInitializeMapEvents(&memory, &cpu);
    int calls_cleared = 1;
    for (unsigned i = 0u; i < WRAM_FIELD_EVENT_CALL_RECORDS_COUNT * 4u; ++i)
        if (bus.bytes[WRAM_FIELD_EVENT_CALL_RECORDS + i] != 0u) calls_cleared = 0;
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80e897u &&
        bus.bytes[WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET] == 0x20u &&
        bus.bytes[WRAM_FIELD_OBJECT_CONDITION_LIST_OFFSET + 1u] == 0x03u &&
        Read16(&bus, WRAM_FIELD_EVENT_BASE) == expected_script_base &&
        bus.bytes[WRAM_FIELD_EVENT_BASE_BANK] == expected_base_bank && calls_cleared &&
        bus.bytes[EVENT_CALL_DEPTH] == 0x6bu &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    free(bus.bytes);
    return ok;
}
static int RunStartIntegration(void) {
    enum { SCRIPT_BANK = 0x92u, SCRIPT_BASE = 0x9234u,
           SCRIPT_LIST = 0x9334u, SCRIPT_BODY = 0x9434u,
           EVENT_SLOT_TIMERS = 0x7fd18cu, EVENT_SLOT_POINTERS = 0x7fd134u,
           EVENT_SLOT_VARIABLES = 0x7fd15cu, EVENT_SLOT_BITS = 0x7fd14cu };
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 0u; cpu.index_is_8_bit = 0u;
    bus.bytes[0x7e0000u + WRAM_FIELD_MAP_ID] = 2u;
    Write16(&bus, CONDITION_TABLE + 4u, 0x0320u);
    Write16(&bus, SCRIPT_TABLE + 6u, 0x1234u);
    bus.bytes[SCRIPT_BANKS + 6u] = 0x03u;
    const Lufia2ExecutionResult initialized = Lufia2FieldInitializeMapEvents(&memory, &cpu);
    bus.bytes[EVENT_CALL_DEPTH] = 0x7fu;
    Write16(&bus, (SCRIPT_BANK << 16) | SCRIPT_BASE, 0x0100u);
    bus.bytes[(SCRIPT_BANK << 16) | SCRIPT_LIST] = 0x06u;
    Write16(&bus, (SCRIPT_BANK << 16) | (SCRIPT_LIST + 1u), 0x0200u);
    cpu.x = 0u; cpu.y = 0x000cu;
    const Lufia2ExecutionResult started = Lufia2FieldStartEvent(&memory, &cpu);
    const int ok = initialized.flow == LUFIA2_EXECUTION_RETURNED &&
        started.flow == LUFIA2_EXECUTION_RETURNED && started.pc == 0x80e78cu &&
        bus.bytes[EVENT_SLOT_TIMERS] == 0x81u &&
        bus.bytes[EVENT_CALL_DEPTH] == 0u &&
        Read16(&bus, EVENT_SLOT_POINTERS) == SCRIPT_BODY &&
        bus.bytes[EVENT_SLOT_POINTERS + 2u] == SCRIPT_BANK &&
        bus.bytes[EVENT_SLOT_VARIABLES] == 6u && bus.bytes[EVENT_SLOT_BITS] == 0u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u;
    free(bus.bytes);
    return ok;
}
static int RunMapPointEventIntegration(void) {
    enum { SCRIPT_BANK = 0x92u, SCRIPT_BASE = 0x9234u,
           SCRIPT_LIST = 0x9334u, SCRIPT_BODY = 0x9434u,
           EVENT_SLOT_TIMERS = 0x7fd18cu, EVENT_SLOT_POINTERS = 0x7fd134u,
           EVENT_SLOT_X = 0x7fd17cu, EVENT_SLOT_Y = 0x7fd184u,
           EVENT_SLOT_VARIABLES = 0x7fd15cu, EVENT_SLOT_BITS = 0x7fd14cu,
           POINT_RECORDS = 0x7ef000u };
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;

    /* Map 2 selects the source table's 3-byte entry at offset 6. */
    bus.bytes[0x7e0000u + WRAM_FIELD_MAP_ID] = 2u;
    Write16(&bus, CONDITION_TABLE + 4u, 0x0320u);
    Write16(&bus, SCRIPT_TABLE + 6u, 0x1234u);
    bus.bytes[SCRIPT_BANKS + 6u] = 3u;
    const Lufia2ExecutionResult initialized =
        Lufia2FieldInitializeMapEvents(&memory, &cpu);

    const uint32_t script_base_address = (SCRIPT_BANK << 16) | SCRIPT_BASE;
    const uint32_t script_list_address = (SCRIPT_BANK << 16) | SCRIPT_LIST;
    Write16(&bus, script_base_address, 0x0100u);
    bus.bytes[script_list_address] = 2u;
    Write16(&bus, script_list_address + 1u, 0x0200u);

    /* Point records are three bytes: selector, X, Y, followed by $FF. */
    Write16(&bus, POINT_RECORDS, 0x0100u);
    bus.bytes[POINT_RECORDS + 0x0100u] = 7u;
    bus.bytes[POINT_RECORDS + 0x0101u] = 1u;
    bus.bytes[POINT_RECORDS + 0x0102u] = 1u;
    bus.bytes[POINT_RECORDS + 0x0103u] = 2u;
    bus.bytes[POINT_RECORDS + 0x0104u] = 5u;
    bus.bytes[POINT_RECORDS + 0x0105u] = 6u;
    bus.bytes[POINT_RECORDS + 0x0106u] = 0xffu;
    bus.bytes[DP_PROBE_X] = 5u;
    bus.bytes[DP_PROBE_Y] = 6u;
    cpu = (Lufia2CpuState){0};
    cpu.program_bank = 0x80u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    cpu.x = 0u; cpu.y = 0u;
    const Lufia2ExecutionResult started =
        Lufia2FieldStartEventAtProbe(&memory, &cpu);
    const int ok = initialized.flow == LUFIA2_EXECUTION_RETURNED &&
        started.flow == LUFIA2_EXECUTION_RETURNED && started.pc == 0x80e816u &&
        Read16(&bus, WRAM_FIELD_EVENT_BASE) == SCRIPT_BASE &&
        bus.bytes[WRAM_FIELD_EVENT_BASE_BANK] == SCRIPT_BANK &&
        bus.bytes[EVENT_SLOT_TIMERS] == 0x81u &&
        Read16(&bus, EVENT_SLOT_POINTERS) == SCRIPT_BODY &&
        bus.bytes[EVENT_SLOT_POINTERS + 2u] == SCRIPT_BANK &&
        bus.bytes[EVENT_SLOT_X] == 5u && bus.bytes[EVENT_SLOT_Y] == 6u &&
        bus.bytes[EVENT_SLOT_VARIABLES] == 2u && bus.bytes[EVENT_SLOT_BITS] == 0u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu;
    if (!ok) fprintf(stderr, "map-point route: init=%u/$%06X start=%u/$%06X base=$%04X/$%02X timer=$%02X pointer=$%04X/$%02X xy=%u,%u vars=%u bits=%u CPU=%02X/%02X/$%04X\n",
        initialized.flow, initialized.pc, started.flow, started.pc,
        Read16(&bus, WRAM_FIELD_EVENT_BASE), bus.bytes[WRAM_FIELD_EVENT_BASE_BANK],
        bus.bytes[EVENT_SLOT_TIMERS], Read16(&bus, EVENT_SLOT_POINTERS),
        bus.bytes[EVENT_SLOT_POINTERS + 2u], bus.bytes[EVENT_SLOT_X],
        bus.bytes[EVENT_SLOT_Y], bus.bytes[EVENT_SLOT_VARIABLES],
        bus.bytes[EVENT_SLOT_BITS], cpu.program_bank, cpu.data_bank, cpu.stack);
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned passed = 0u;
    passed += (unsigned)RunCase(0x1234u, 3u, 0x9234u, 0x92u);
    passed += (unsigned)RunCase(0xffffu, 0x47u, 0xffffu, 0xffu);
    passed += (unsigned)RunStartIntegration();
    passed += (unsigned)RunMapPointEventIntegration();
    if (passed != 4u) {
        fprintf(stderr, "FAIL map event initialization cases: %u/4 passed\n", passed);
        return 1;
    }
    puts("map event initialization checks: 4 passed (condition offset, script translation/sentinel, 32 cleared call bytes, list start, and composed map→point→event-slot route)");
    return 0;
}
