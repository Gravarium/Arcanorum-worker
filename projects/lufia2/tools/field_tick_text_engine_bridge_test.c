#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SCRIPT = 0x7e8000u, PROMPT_ELAPSED = 0x1266u };

typedef struct Bus {
    uint8_t *bytes;
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t failed;
} Bus;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16u);
    const uint16_t offset = (uint16_t)address;
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static void Put16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Bus *bus = context;
    static const uint32_t targets[] = {0x848000u, 0x80c21au};
    static const uint32_t sites[] = {0x809c72u, 0x809c76u};
    static const uint8_t frames[] = {3u, 2u};
    if (bus->calls >= 2u || target != targets[bus->calls] ||
        site != sites[bus->calls] || frame_size != frames[bus->calls]) {
        bus->failed = 1u;
        return 0u;
    }
    ++bus->calls;
    if (frame_size == 3u)
        SimulateRtlFrame(bus->memory, cpu);
    else
        SimulateRtsFrame(bus->memory, cpu);
    cpu->program_bank = (uint8_t)(site >> 16u);
    return 1u;
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.memory = &memory;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    Write(&bus, WRAM_TEXT_STATE, 0x80u);
    Write(&bus, TEXT_PRINT_COUNTDOWN, 0u);
    Write(&bus, WRAM_FIELD_CONTROL_CHANGE_PENDING, 0xffu);
    Write(&bus, TEXT_SCRIPT_BANK, 0x7eu);
    Put16(&bus, TEXT_SCRIPT_POINTER, 0x8000u);
    Write(&bus, SCRIPT, 0x01u); /* WAIT_FOR_BUTTON */
    Put16(&bus, 0x80ca16u, 0x9db3u); /* opcode $01 handler */
    Write(&bus, TEXT_PROMPT_TIMER, 0x12u);
    Write(&bus, PROMPT_ELAPSED, 0xa5u);

    const Lufia2ExecutionResult result =
        Lufia2FieldEventTickWithServices(&memory, &cpu, Child, &bus);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x809db2u && bus.calls == 2u && !bus.failed &&
        Read(&bus, WRAM_TEXT_STATE) == 0x82u &&
        Read(&bus, TEXT_PROMPT_TIMER) == 0x12u &&
        Read(&bus, PROMPT_ELAPSED) == 0u &&
        Read(&bus, TEXT_SCRIPT_POINTER) == 0x01u &&
        Read(&bus, TEXT_SCRIPT_POINTER + 1u) == 0x80u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr,
                "field/text bridge failed: flow=%u pc=$%06X calls=%u failed=%u state=$%02X cursor=$%02X%02X stack=$%04X\n",
                result.flow, result.pc, bus.calls, bus.failed,
                Read(&bus, WRAM_TEXT_STATE),
                Read(&bus, TEXT_SCRIPT_POINTER + 1u),
                Read(&bus, TEXT_SCRIPT_POINTER), cpu.stack);
    }
    free(bus.bytes);
    if (!ok) return 1;
    puts("field/text bridge: field tick ran timer children then actual text WAIT_FOR_BUTTON opcode and restored cursor/CPU frame");
    return 0;
}
