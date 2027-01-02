#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) | ((uint16_t)Read(bus, address + 1u) << 8u));
}
static int RunSetPointer(uint16_t input, uint8_t base_bank, uint16_t expected_a,
                         uint16_t expected_y, uint8_t expected_dbr) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = input;
    cpu.data_bank = 0x55u;
    Write(&bus, WRAM_FIELD_EVENT_BASE_BANK, base_bank);
    const Lufia2ExecutionResult result = Lufia2FieldSetEventPointer(
        &memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80e911u && cpu.y == expected_y &&
        cpu.data_bank == expected_dbr && cpu.accumulator == expected_a &&
        cpu.stack == 0x1ff0u && !cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal;
    if (!ok)
        fprintf(stderr, "set event pointer failed: input=$%04X A=$%04X base=$%02X Y=$%04X/$%04X DBR=$%02X/$%02X S=$%04X M/X=%u/%u D=%u flow=%u pc=$%06X\n",
            input, cpu.accumulator, base_bank, cpu.y, expected_y, cpu.data_bank, expected_dbr,
            cpu.stack, cpu.accumulator_is_8_bit, cpu.index_is_8_bit, cpu.decimal,
            result.flow, result.pc);
    free(bus.bytes);
    return ok;
}

static int RunRewind(uint16_t input_y, uint8_t input_bank,
                     uint16_t expected_y, uint8_t expected_bank) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = input_bank;
    cpu.stack = 0x1ff0u;
    cpu.y = input_y;
    cpu.accumulator_is_8_bit = 1u;
    Write(&bus, WRAM_FIELD_EVENT_RUNNING_BANK, input_bank);
    const Lufia2ExecutionResult result = Lufia2FieldRewindEventByte(
        &memory, &cpu, NULL, NULL);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80e8e1u && cpu.y == expected_y &&
        cpu.data_bank == expected_bank &&
        Read(&bus, WRAM_FIELD_EVENT_RUNNING_BANK) == expected_bank &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal;
    if (!ok)
        fprintf(stderr, "rewind failed: Y=$%04X bank=$%02X -> Y=$%04X/$%04X bank=$%02X/$%02X flow=%u\n",
            input_y, input_bank, cpu.y, expected_y, cpu.data_bank,
            expected_bank, result.flow);
    free(bus.bytes);
    return ok;
}

static int RunPublish(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x84u;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x8123u;
    cpu.accumulator = 0xbeefu;
    const Lufia2ExecutionResult result = Lufia2FieldPublishEventPointer(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x80e8f3u &&
        Read16(&bus, WRAM_FIELD_EVENT_RUNNING_POINTER) == 0x8123u &&
        Read(&bus, WRAM_FIELD_EVENT_RUNNING_BANK) == 0x84u &&
        cpu.accumulator == 0xbeefu && cpu.y == 0x8123u && cpu.data_bank == 0x84u &&
        cpu.stack == 0x1ff0u && !cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal;
    if (!ok)
        fprintf(stderr, "publish failed: ptr=$%04X bank=$%02X A=$%04X S=$%04X flow=%u pc=$%06X\n",
            Read16(&bus, WRAM_FIELD_EVENT_RUNNING_POINTER),
            Read(&bus, WRAM_FIELD_EVENT_RUNNING_BANK), cpu.accumulator,
            cpu.stack, result.flow, result.pc);
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!RunSetPointer(0x7000u, 0x82u, 0xf083u, 0xf000u, 0x83u) ||
        !RunSetPointer(0x9000u, 0x82u, 0x9000u, 0x9000u, 0x82u) ||
        !RunSetPointer(0x0000u, 0xffu, 0x8000u, 0x8000u, 0x00u) ||
        !RunRewind(0x8000u, 0x82u, 0xffffu, 0x81u) ||
        !RunRewind(0x8001u, 0x82u, 0x8000u, 0x82u) ||
        !RunPublish()) return 1;
    puts("event pointer cursor: set/read-window selection, backward bank rollover, and pointer publication passed");
    return 0;
}
