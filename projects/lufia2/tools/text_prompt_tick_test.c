#include "core/cpu_internal.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, PROMPT_TIMER = 0x7e1265u, PROMPT_ELAPSED = 0x7e1266u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int RunTimerWait(uint8_t timer, uint8_t elapsed, uint8_t expected) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    Write(&bus, PROMPT_TIMER, timer);
    Write(&bus, PROMPT_ELAPSED, elapsed);
    const Lufia2ExecutionResult seed = ExecutionReturned(0x809db2u);
    const Lufia2ExecutionResult result = Lufia2TextPromptTickWithServices(
        &memory, &cpu, seed, NULL, NULL);
    const int ok = result.flow == seed.flow && result.pc == seed.pc &&
        Read(&bus, PROMPT_ELAPSED) == expected && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x80u;
    if (!ok) {
        fprintf(stderr, "timer wait timer=$%02X elapsed=$%02X => $%02X, result=%u/$%06X\n",
                timer, elapsed, Read(&bus, PROMPT_ELAPSED), result.flow, result.pc);
    }
    free(bus.bytes);
    return ok;
}

static int RunNoButtonWait(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    const Lufia2ExecutionResult seed = ExecutionReturned(0x809db2u);
    const Lufia2ExecutionResult result = Lufia2TextPromptTickWithServices(
        &memory, &cpu, seed, NULL, NULL);
    const int ok = result.flow == seed.flow && result.pc == seed.pc &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u;
    if (!ok)
        fprintf(stderr, "no-button wait result=%u/$%06X stack=$%04X\n",
                result.flow, result.pc, cpu.stack);
    free(bus.bytes);
    return ok;
}

static int RunTimerExpiryClosesWindow(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    Write(&bus, PROMPT_TIMER, 3u);
    Write(&bus, PROMPT_ELAPSED, 3u);
    Write(&bus, 0x7e099bu, 0x08u);
    const Lufia2ExecutionResult seed = ExecutionReturned(0x809db2u);
    const Lufia2ExecutionResult result = Lufia2TextPromptTickWithServices(
        &memory, &cpu, seed, NULL, NULL);
    const int ok = result.flow == seed.flow && result.pc == seed.pc &&
        Read(&bus, PROMPT_ELAPSED) == 4u && Read(&bus, 0x7e099bu) == 0u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u;
    if (!ok) {
        fprintf(stderr, "timer expiry timer=$03 elapsed=$03 => elapsed=$%02X state=$%02X result=%u/$%06X\n",
                Read(&bus, PROMPT_ELAPSED), Read(&bus, 0x7e099bu), result.flow, result.pc);
    }
    free(bus.bytes);
    return ok;
}

static int RunButtonPrompt(uint8_t held, uint8_t pressed, int should_close) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    Write(&bus, 0x46u, held);
    Write(&bus, 0x4au, pressed);
    Write(&bus, 0x7e099bu, 0x08u);
    const Lufia2ExecutionResult seed = ExecutionReturned(0x809db2u);
    const Lufia2ExecutionResult result = Lufia2TextPromptTickWithServices(
        &memory, &cpu, seed, NULL, NULL);
    const int closed = Read(&bus, 0x7e099bu) == 0u;
    const int ok = result.flow == seed.flow && result.pc == seed.pc &&
        closed == should_close && cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u;
    if (!ok) {
        fprintf(stderr, "button prompt held=$%02X pressed=$%02X closed=%d expected=%d\\n",
                held, pressed, closed, should_close);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    const unsigned passed = (unsigned)RunTimerWait(3u, 0u, 1u) +
        (unsigned)RunTimerWait(1u, 0u, 1u) +
        (unsigned)RunTimerWait(0xffu, 0xfeu, 0xffu) +
        (unsigned)RunTimerWait(0xffu, 0xffu, 0u) +
        (unsigned)RunNoButtonWait() +
        (unsigned)RunTimerExpiryClosesWindow() +
        (unsigned)RunButtonPrompt(0x80u, 0x80u, 1) +
        (unsigned)RunButtonPrompt(0x20u, 0x20u, 1) +
        (unsigned)RunButtonPrompt(0x40u, 0x40u, 0);
    if (passed != 9u) {
        fprintf(stderr, "text prompt tick checks: %u/9 passed\n", passed);
        return 1;
    }
    puts("text prompt tick checks: 9 passed (timer wait, equality, 8-bit wrap, strict expiry, A/L advance, X ignored)");
    return 0;
}
