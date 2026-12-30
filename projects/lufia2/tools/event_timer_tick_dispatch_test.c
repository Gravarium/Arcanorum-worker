#include "lufia2/field.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    SLOT_POINTERS = 0x7fd134u,
    SLOT_TIMERS = 0x7fd18cu,
    OPCODE_TABLE = 0x80e5a4u,
    SCRIPT_0 = 0x908000u,
    SCRIPT_1 = 0x908100u
};

typedef struct Bus {
    uint8_t *bytes;
    uint32_t timer_writes[16];
    uint8_t timer_values[16];
    unsigned timer_write_count;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if (address >= SLOT_TIMERS && address < SLOT_TIMERS + 8u &&
        bus->timer_write_count < 16u) {
        const unsigned at = bus->timer_write_count++;
        bus->timer_writes[at] = address;
        bus->timer_values[at] = value;
    }
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static int Check(int ok, const char *label) {
    if (ok) return 0;
    fprintf(stderr, "FAIL %s\n", label);
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), {0}, {0}, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x7eu;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;

    /* Two synthetic slot scripts each execute opcode $00 (end). */
    Write16(&bus, OPCODE_TABLE, 0xcc42u);
    Write(&bus, SCRIPT_0, 0x00u);
    Write(&bus, SCRIPT_1, 0x00u);
    Write16(&bus, SLOT_POINTERS, 0x8000u);
    Write(&bus, SLOT_POINTERS + 2u, 0x90u);
    Write16(&bus, SLOT_POINTERS + 3u, 0x8100u);
    Write(&bus, SLOT_POINTERS + 5u, 0x90u);
    Write(&bus, SLOT_TIMERS, 0x81u);
    Write(&bus, SLOT_TIMERS + 1u, 0x81u);
    bus.timer_write_count = 0u;

    const Lufia2ExecutionResult result = Lufia2FieldEventTimerTick(&memory, &cpu);
    int failures = 0;
    failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED, "tick returns normally");
    failures |= Check(result.pc == 0x80cc25u, "tick returns at $80:CC25");
    failures |= Check(bus.bytes[SLOT_TIMERS] == 0u, "slot 0 script ends");
    failures |= Check(bus.bytes[SLOT_TIMERS + 1u] == 0u, "slot 1 script ends");
    failures |= Check(bus.timer_write_count == 4u, "exactly four timer writes");
    failures |= Check(bus.timer_writes[0] == SLOT_TIMERS && bus.timer_values[0] == 0x80u,
                      "slot 0 decrements first");
    failures |= Check(bus.timer_writes[1] == SLOT_TIMERS && bus.timer_values[1] == 0u,
                      "slot 0 ends before slot 1 resumes");
    failures |= Check(bus.timer_writes[2] == SLOT_TIMERS + 1u && bus.timer_values[2] == 0x80u,
                      "slot 1 decrements second");
    failures |= Check(bus.timer_writes[3] == SLOT_TIMERS + 1u && bus.timer_values[3] == 0u,
                      "slot 1 ends in the same tick");
    failures |= Check(cpu.stack == 0x1ff0u, "stack restored after both scripts");
    if (failures) {
        fprintf(stderr, "tick result flow=%u pc=%06x dispatches=%u writes=%u\n",
                (unsigned)result.flow, (unsigned)result.pc,
                (unsigned)result.dispatches, bus.timer_write_count);
        free(bus.bytes);
        return 1;
    }
    puts("event timer tick dispatch checks: 10 passed");
    free(bus.bytes);
    return 0;
}
