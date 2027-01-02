#include "core/cpu_internal.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SCRIPT = 0x7e8000u,
       SCRIPT_POINTER = 0x7e09b7u, SCRIPT_BANK = 0x7e09b9u,
       PROMPT_TIMER = 0x7e1265u, PROMPT_ELAPSED = 0x7e1266u,
       HANDLER_TABLE_WAIT = 0x80ca16u, HANDLER_TABLE_TIMER = 0x80caa6u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, SCRIPT_BANK, 0x7eu);
    Write16(&bus, SCRIPT_POINTER, 0x8000u);
    Write(&bus, 0x7e099bu, 0u); /* text-state command mode */
    Write(&bus, SCRIPT, 0x49u); /* prompt timer byte store */
    Write(&bus, SCRIPT + 1u, 0xffu);
    Write(&bus, SCRIPT + 2u, 0x01u); /* WAIT_FOR_BUTTON */
    Write16(&bus, HANDLER_TABLE_WAIT, 0x9db3u);
    Write16(&bus, HANDLER_TABLE_TIMER, 0xb837u);
    Write(&bus, PROMPT_TIMER, 0x12u);
    Write(&bus, PROMPT_ELAPSED, 0xa5u);

    const Lufia2ExecutionResult result = Lufia2TextEngineStepBody(
        &memory, &cpu, ExecutionReturned(0x809db2u));
    const int engine_ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x809db2u && Read(&bus, PROMPT_ELAPSED) == 0u &&
        Read(&bus, PROMPT_TIMER) == 0xffu &&
        Read16(&bus, SCRIPT_POINTER) == 0x8003u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.stack == 0x1ff0u;
    const Lufia2ExecutionResult prompt = Lufia2TextPromptTickWithServices(
        &memory, &cpu, result, NULL, NULL);
    const int prompt_ok = prompt.flow == result.flow && prompt.pc == result.pc &&
        Read(&bus, PROMPT_ELAPSED) == 1u && Read(&bus, PROMPT_TIMER) == 0xffu &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu && cpu.stack == 0x1ff0u;
    const int ok = engine_ok && prompt_ok;
    if (!ok) {
        fprintf(stderr,
                "timer/wait op flow=%u pc=$%06X elapsed=$%02X timer=$%02X ptr=$%02X%02X stack=$%04X prompt=%u/$%06X\n",
                result.flow, result.pc, Read(&bus, PROMPT_ELAPSED),
                Read(&bus, PROMPT_TIMER), Read(&bus, SCRIPT_POINTER + 1u),
                Read(&bus, SCRIPT_POINTER), cpu.stack, prompt.flow, prompt.pc);
    }
    free(bus.bytes);
    if (!ok) return 1;
    puts("text timer chain: passed (opcode $49 operand, opcode $01 elapsed reset, timer preserved, prompt tick and cursor/CPU return)");
    return 0;
}
