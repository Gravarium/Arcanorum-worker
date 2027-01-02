#include "core/cpu_internal.h"
#include "core/joypad.h"
#include "lufia2/field.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    SCRIPT = 0x7e8000u,
    PROMPT_ELAPSED = 0x1266u,
    SCRIPT_BASE = 0x099eu,
    SCRIPT_BASE_BANK = 0x09a0u
};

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

static int RunChoice(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.memory = &memory;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x00u;
    cpu.stack = 0x1ff0u;
    cpu.x = 4u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    /* A synthetic per-map Scene record resolves event key $42 to $87:8060. */
    Put16(&bus, WRAM_SCENE_RECORD_BASE, 0x8000u);
    Write(&bus, WRAM_SCENE_RECORD_BANK, 0x87u);
    Put16(&bus, 0x878004u, 0x0020u);
    Put16(&bus, 0x878020u, 0x0040u);
    Write(&bus, 0x878040u, 0x42u);
    Put16(&bus, 0x878041u, 0x0060u);
    Write(&bus, 0x878043u, 0xffu);
    cpu.accumulator = 0x42u;
    const Lufia2ExecutionResult begin =
        Lufia2FieldBeginEventControl(&memory, &cpu);
    if (begin.flow != LUFIA2_EXECUTION_RETURNED || begin.pc != 0x83b746u ||
        Read(&bus, WRAM_TEXT_STATE) != 0x80u ||
        Read(&bus, TEXT_SCRIPT_POINTER) != 0x60u ||
        Read(&bus, TEXT_SCRIPT_POINTER + 1u) != 0x80u ||
        Read(&bus, TEXT_SCRIPT_BANK) != 0x87u) {
        fprintf(stderr, "scene event did not install text pointer: flow=%u pc=$%06X pointer=$%02X%02X bank=$%02X\n",
                begin.flow, begin.pc, Read(&bus, TEXT_SCRIPT_POINTER + 1u),
                Read(&bus, TEXT_SCRIPT_POINTER), Read(&bus, TEXT_SCRIPT_BANK));
        free(bus.bytes);
        return 0;
    }

    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, TEXT_PRINT_COUNTDOWN, 0u);
    Write(&bus, WRAM_FIELD_CONTROL_CHANGE_PENDING, 0xffu);
    Write(&bus, 0x878060u, 0x0bu); /* CHOICE from the keyed scene record */
    Put16(&bus, 0x80ca2au, 0x9f37u); /* opcode $0B handler */
    Write(&bus, TEXT_WINDOW_STATE, 0x02u); /* choice already shown */
    Write(&bus, TEXT_CHOICE_INDEX, 1u);
    Put16(&bus, TEXT_CHOICE_TABLE, 0x9000u);
    Write(&bus, TEXT_CHOICE_TABLE_BANK, 0x87u);
    Write(&bus, TEXT_CHOICE_COUNT, 2u);
    Put16(&bus, 0x879002u, 0x0090u); /* selected relative target */
    Write(&bus, 0x878090u, 0x1au); /* SET_FLAG */
    Write(&bus, 0x878091u, 0x0bu); /* synthetic quest flag */
    Write(&bus, 0x878092u, 0x15u); /* GOTO_IF_FLAG */
    Write(&bus, 0x878093u, 0x0bu);
    Put16(&bus, 0x878094u, 0x0010u); /* scene-base-relative branch target */
    Write(&bus, 0x878010u, 0x01u); /* WAIT_FOR_BUTTON at branch target */
    Put16(&bus, 0x80ca16u, 0x9db3u); /* opcode $01 handler */
    Put16(&bus, 0x80ca3eu, 0xa288u); /* opcode $15 handler */
    Put16(&bus, 0x80ca48u, 0xa392u); /* opcode $1A handler */
    Write(&bus, 0x80be48u, 0x08u); /* synthetic event-flag mask for flag $0B */
    Write(&bus, 0x7e0000u + DP_BUTTONS_HELD + JOYPAD_LOW_BYTE, JOY_LOW_A);
    Write(&bus, 0x7e0000u + DP_BUTTONS_PRESSED + JOYPAD_LOW_BYTE, JOY_LOW_A);

    const Lufia2ExecutionResult result =
        Lufia2FieldEventTickWithServices(&memory, &cpu, Child, &bus);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x809db2u && bus.calls == 2u && !bus.failed &&
        Read(&bus, TEXT_SCRIPT_POINTER) == 0x11u &&
        Read(&bus, TEXT_SCRIPT_POINTER + 1u) == 0x80u &&
        Read(&bus, TEXT_SCRIPT_BANK) == 0x87u &&
        Read(&bus, TEXT_CHOICE_INDEX) == 1u &&
        (Read(&bus, WRAM_EVENT_FLAGS + 1u) & 0x08u) != 0u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr,
                "field/text choice bridge failed: flow=%u pc=$%06X calls=%u failed=%u target=$%02X%02X bank=$%02X choice=%u PB/DB=$%02X/$%02X stack=$%04X\n",
                result.flow, result.pc, bus.calls, bus.failed,
                Read(&bus, TEXT_SCRIPT_POINTER + 1u),
                Read(&bus, TEXT_SCRIPT_POINTER), Read(&bus, TEXT_SCRIPT_BANK),
                Read(&bus, TEXT_CHOICE_INDEX), cpu.program_bank,
                cpu.data_bank, cpu.stack);
    }
    free(bus.bytes);
    return ok;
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
    if (!RunChoice()) return 1;
    puts("field/text bridge: choice target sets a flag, branches on it, then reaches WAIT_FOR_BUTTON");
    return 0;
}
