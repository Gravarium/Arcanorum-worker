#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, EVENT_BANK_BYTE = WRAM_FIELD_EVENT_RUNNING_BANK };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t bad;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t ReadByte(void *context, Lufia2CpuState *cpu, uint32_t target,
                        uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    const uint32_t expected_site = state->calls == 0u ? 0x80e8adu : 0x80e8b1u;
    if (state->calls >= 2u || target != 0x80e8b9u || site != expected_site ||
        frame_size != 2u) {
        state->bad = 1u;
        return 0u;
    }
    const Lufia2ExecutionResult result = Lufia2FieldReadEventByte(
        state->memory, cpu, NULL, NULL);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80e8cfu) {
        state->bad = 1u;
        return 0u;
    }
    SimulateRtsFrame(state->memory, cpu);
    ++state->calls;
    return 1u;
}

static int RunWord(uint8_t bank, uint16_t pointer, uint8_t low, uint8_t high,
                   uint16_t expected_pointer, uint8_t expected_bank) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = bank;
    cpu.stack = 0x1ff0u;
    cpu.y = pointer;
    cpu.accumulator_is_8_bit = 1u;
    Write(&bus, 0x7f0000u | EVENT_BANK_BYTE, bank);
    Write(&bus, ((uint32_t)bank << 16) | pointer, low);
    if (pointer == 0xffffu)
        Write(&bus, ((uint32_t)(uint8_t)(bank + 1u) << 16) | 0x8000u, high);
    else
        Write(&bus, ((uint32_t)bank << 16) | (uint16_t)(pointer + 1u), high);
    ChildState child = {.memory = &memory};
    const Lufia2ExecutionResult result = Lufia2FieldReadEventWord(
        &memory, &cpu, ReadByte, &child);
    const uint16_t expected_word = (uint16_t)(low | ((uint16_t)high << 8u));
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80e8b8u && child.calls == 2u && !child.bad &&
        cpu.accumulator == expected_word && cpu.y == expected_pointer &&
        Read(&bus, 0x7f0000u | EVENT_BANK_BYTE) == expected_bank &&
        cpu.data_bank == expected_bank && cpu.program_bank == 0x80u &&
        cpu.stack == 0x1ff0u && !cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal;
    if (!ok)
        fprintf(stderr, "event word failed: %02X:%04X -> %02X:%04X expected A=$%04X got=$%04X calls=%u bank=$%02X/$%02X flow=%u pc=$%06X bad=%u\n",
            bank, pointer, cpu.data_bank, cpu.y, expected_word, cpu.accumulator,
            child.calls, Read(&bus, 0x7f0000u | EVENT_BANK_BYTE), expected_bank,
            result.flow, result.pc, child.bad);
    free(bus.bytes);
    return ok;
}

static int CheckInvalidWidthHandoff(void) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2FieldReadEventWord(
        NULL, &cpu, ReadByte, NULL);
    return result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == 0x80e8adu &&
        cpu.stack == 0x1ff0u;
}

int main(void) {
    if (!RunWord(0x82u, 0x90feu, 0x34u, 0x12u, 0x9100u, 0x82u) ||
        !RunWord(0x80u, 0xffffu, 0xabu, 0xcdu, 0x8001u, 0x81u) ||
        !CheckInvalidWidthHandoff()) return 1;
    puts("event word reader: actual byte reader composed for in-bank and $FFFF→next-bank wrap; invalid X8 handoff passed");
    return 0;
}
