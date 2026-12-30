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
};

typedef struct Bus {
    uint8_t *bytes;
    uint32_t timer_writes[64];
    uint8_t timer_values[64];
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
    if (address >= SLOT_TIMERS && address < SLOT_TIMERS + 8u) {
        const unsigned at = bus->timer_write_count++;
        if (at < 64u) {
            bus->timer_writes[at] = address;
            bus->timer_values[at] = value;
        }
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

    /* All eight synthetic slot scripts each execute opcode $00 (end). */
    Write16(&bus, OPCODE_TABLE, 0xcc42u);
    for (unsigned slot = 0u; slot < 8u; ++slot) {
        const uint16_t script = (uint16_t)(0x8000u + 0x100u * slot);
        const uint32_t script_address = 0x900000u | script;
        Write(&bus, script_address, 0x00u);
        Write16(&bus, SLOT_POINTERS + 3u * slot, script);
        Write(&bus, SLOT_POINTERS + 3u * slot + 2u, 0x90u);
        Write(&bus, SLOT_TIMERS + slot, 0x81u);
    }
    bus.timer_write_count = 0u;

    const Lufia2ExecutionResult result = Lufia2FieldEventTimerTick(&memory, &cpu);
    int failures = 0;
    failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED, "tick returns normally");
    failures |= Check(result.pc == 0x80cc25u, "tick returns at $80:CC25");
    int timers_clear = 1;
    for (unsigned slot = 0u; slot < 8u; ++slot)
        timers_clear = timers_clear && bus.bytes[SLOT_TIMERS + slot] == 0u;
    failures |= Check(timers_clear, "all eight scripts end and disarm");
    failures |= Check(bus.timer_write_count == 16u, "exactly sixteen timer writes");
    int writes_ordered = bus.timer_write_count == 16u;
    for (unsigned slot = 0u; slot < 8u; ++slot) {
        const unsigned at = 2u * slot;
        writes_ordered = writes_ordered &&
            bus.timer_writes[at] == SLOT_TIMERS + slot &&
            bus.timer_values[at] == 0x80u &&
            bus.timer_writes[at + 1u] == SLOT_TIMERS + slot &&
            bus.timer_values[at + 1u] == 0u;
    }
    failures |= Check(writes_ordered,
                      "each slot decrements and ends before the next resumes");
    failures |= Check(cpu.stack == 0x1ff0u, "stack restored after all scripts");
    if (failures) {
        fprintf(stderr, "tick result flow=%u pc=%06x dispatches=%u writes=%u\n",
                (unsigned)result.flow, (unsigned)result.pc,
                (unsigned)result.dispatches, bus.timer_write_count);
        free(bus.bytes);
        return 1;
    }
    puts("event timer tick dispatch checks: 6 passed (all eight due slots)");
    free(bus.bytes);
    return 0;
}
