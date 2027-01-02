#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    SLOT_POINTERS = 0x7fd134u,
    SLOT_TIMERS = 0x7fd18cu,
    EVENT_BASE = 0x7fd194u,
    EVENT_BASE_BANK = 0x7fd196u,
    STAIR_STATE = 0x7fd0bfu,
    DP_ACTOR_SLOT = 0x00a7u,
    OPCODE_TABLE = 0x80e5a4u,
    BANK = 0x90u,
    HEADER = 0x9000u,
    LIST = 0x9100u,
    RESET_SCRIPT = 0x9200u,
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
                      ((uint16_t)Read(bus, address + 1u) << 8u));
}

static int Check(int ok, const char *label) {
    if (ok) return 0;
    fprintf(stderr, "FAIL %s\n", label);
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.stack = 0x1ff0u;
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;

    /* Event start arms slot 0 at $81; its same-step timer tick executes $AB. */
    Write16(&bus, OPCODE_TABLE, 0xcc42u);             /* $00: END */
    Write16(&bus, OPCODE_TABLE + 2u * 0x63u, 0xdde3u); /* $63: start event */
    Write16(&bus, OPCODE_TABLE + 2u * 0xabu, 0xd8c8u); /* $AB: reset stairs */
    Write16(&bus, EVENT_BASE, HEADER);
    Write(&bus, EVENT_BASE_BANK, BANK);
    Write16(&bus, ((uint32_t)BANK << 16u) | HEADER, 0x0100u);
    Write(&bus, ((uint32_t)BANK << 16u) | LIST, 6u);
    Write16(&bus, ((uint32_t)BANK << 16u) | (LIST + 1u), 0x0200u);
    Write(&bus, ((uint32_t)BANK << 16u) | RESET_SCRIPT, 0xabu);
    Write(&bus, ((uint32_t)BANK << 16u) | (RESET_SCRIPT + 1u), 0x00u);
    Write(&bus, 0x008fu, 0x12u);
    Write(&bus, 0x0091u, 0x34u);
    Write(&bus, STAIR_STATE, 0x17u);
    Write(&bus, DP_ACTOR_SLOT, 0u);
    cpu.y = 0x000cu;

    const Lufia2ExecutionResult start = Lufia2FieldStartEvent(&memory, &cpu);
    const uint8_t armed_timer = Read(&bus, SLOT_TIMERS);
    const Lufia2ExecutionResult tick =
        Lufia2FieldEventTimerTick(&memory, &cpu);
    int failures = 0;
    failures |= Check(start.flow == LUFIA2_EXECUTION_RETURNED &&
                      armed_timer == 0x81u,
                      "event start arms the new slot before its first timer tick");
    failures |= Check(tick.flow == LUFIA2_EXECUTION_RETURNED &&
                      tick.pc == 0x80cc25u,
                      "timer pass returns after the started script");
    failures |= Check(Read(&bus, STAIR_STATE) == 0xffu,
                      "$AB in newly started slot resets stair state same tick");
    failures |= Check(Read(&bus, SLOT_TIMERS) == 0u &&
                      Read16(&bus, SLOT_POINTERS) == RESET_SCRIPT &&
                      Read(&bus, SLOT_POINTERS + 2u) == BANK,
                      "started script executes and ends on its first timer tick");
    failures |= Check(cpu.stack == 0x1ff0u,
                      "nested start and timer calls restore stack");

    if (failures)
        fprintf(stderr, "tick flow=%u pc=$%06x stair=$%02x timers=$%02x/$%02x\n",
                (unsigned)tick.flow, (unsigned)tick.pc, Read(&bus, STAIR_STATE),
                Read(&bus, SLOT_TIMERS), Read(&bus, SLOT_TIMERS + 1u));
    else
        puts("same-tick event stair reset checks: 5 passed");
    free(bus.bytes);
    return failures ? 1 : 0;
}
