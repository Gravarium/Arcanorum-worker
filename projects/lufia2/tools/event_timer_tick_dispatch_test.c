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
    OPCODE_TABLE = 0x80e5a4u,
    START_EVENT_TABLE_ENTRY = 0x80e66au,
    EVENT_OPCODE_START_EVENT_AND_END = 0xdde3u,
    EVENT_OPCODE_WAIT = 0xd319u,
    BANK = 0x90u,
    EVENT_HEADER = 0x9000u,
    EVENT_LIST = 0x9100u,
    SCRIPT = 0x9200u,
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

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) |
                      ((uint16_t)Read(bus, address + 1u) << 8));
}

static int Check(int ok, const char *label) {
    if (ok) return 0;
    fprintf(stderr, "FAIL %s\n", label);
    return 1;
}

static int CheckSameTickSlotOrdering(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    memset(bus->timer_writes, 0, sizeof(bus->timer_writes));
    memset(bus->timer_values, 0, sizeof(bus->timer_values));
    bus->timer_write_count = 0u;

    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x7eu;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;

    /* Slot 0 runs $63: start event-list entry 0, then end this slot.
     * The same script is staged in the newly allocated slot. */
    Write16(bus, OPCODE_TABLE, 0xcc42u);
    Write16(bus, START_EVENT_TABLE_ENTRY, EVENT_OPCODE_START_EVENT_AND_END);
    Write16(bus, EVENT_BASE, EVENT_HEADER);
    Write(bus, EVENT_BASE_BANK, BANK);
    Write16(bus, ((uint32_t)BANK << 16) | EVENT_HEADER, 0x0100u);
    Write(bus, ((uint32_t)BANK << 16) | EVENT_LIST, 0x00u);
    Write16(bus, ((uint32_t)BANK << 16) | (EVENT_LIST + 1u), 0x0200u);
    Write(bus, ((uint32_t)BANK << 16) | SCRIPT, 0x63u);
    Write16(bus, SLOT_POINTERS, SCRIPT);
    Write(bus, SLOT_POINTERS + 2u, BANK);
    Write(bus, SLOT_TIMERS, 0x81u);
    bus->timer_write_count = 0u;

    const Lufia2ExecutionResult result = Lufia2FieldEventTimerTick(memory, &cpu);
    int failures = 0;
    failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                      result.pc == 0x80cc25u,
                      "same-tick spawned event returns normally");
    failures |= Check(bus->timer_write_count == 6u,
                      "two resumed scripts make six ordered timer writes");
    static const uint32_t expected_addresses[] = {
        SLOT_TIMERS, SLOT_TIMERS + 1u, SLOT_TIMERS,
        SLOT_TIMERS + 1u, SLOT_TIMERS, SLOT_TIMERS + 1u,
    };
    static const uint8_t expected_values[] = {0x80u, 0x81u, 0u, 0x80u, 0x81u, 0u};
    int ordered = bus->timer_write_count == 6u;
    for (unsigned i = 0u; i < 6u && ordered; ++i)
        ordered = bus->timer_writes[i] == expected_addresses[i] &&
                  bus->timer_values[i] == expected_values[i];
    failures |= Check(ordered,
                      "slot 0 arms slot 1 in the same pass; slot 1 re-arms passed slot 0");
    failures |= Check(bus->bytes[SLOT_TIMERS] == 0x81u &&
                      bus->bytes[SLOT_TIMERS + 1u] == 0u,
                      "new lower slot remains armed for a later tick");
    failures |= Check(Read16(bus, SLOT_POINTERS) == SCRIPT &&
                      bus->bytes[SLOT_POINTERS + 2u] == BANK,
                      "re-armed lower slot retains its script pointer");
    failures |= Check(cpu.stack == 0x1ff0u,
                      "same-tick event starts restore the caller stack");
    if (failures) {
        fprintf(stderr, "cross-slot flow=%u pc=%06x dispatches=%u writes=%u timers=%02x/%02x\n",
                (unsigned)result.flow, (unsigned)result.pc,
                (unsigned)result.dispatches, bus->timer_write_count,
                bus->bytes[SLOT_TIMERS], bus->bytes[SLOT_TIMERS + 1u]);
        for (unsigned i = 0u; i < bus->timer_write_count && i < 12u; ++i)
            fprintf(stderr, "  write[%u]=%06x:%02x\n", i,
                    bus->timer_writes[i], bus->timer_values[i]);
    }
    return failures;
}

static int CheckWaitResumePointer(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    memset(bus->timer_writes, 0, sizeof(bus->timer_writes));
    memset(bus->timer_values, 0, sizeof(bus->timer_values));
    bus->timer_write_count = 0u;

    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.stack = 0x1ff0u;
    cpu.data_bank = 0x7eu;
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;

    const uint16_t script = 0x9300u;
    const uint32_t script_address = 0x900000u | script;
    Write16(bus, OPCODE_TABLE, 0xcc42u);
    Write16(bus, OPCODE_TABLE + 2u * 0x11u, EVENT_OPCODE_WAIT);
    Write(bus, script_address, 0x11u);       /* WAIT */
    Write(bus, script_address + 1u, 0x02u);  /* two timer ticks */
    Write(bus, script_address + 2u, 0x00u);  /* END on resume */
    Write16(bus, SLOT_POINTERS, script);
    Write(bus, SLOT_POINTERS + 2u, BANK);
    Write(bus, SLOT_TIMERS, 0x81u);
    bus->timer_write_count = 0u;

    int failures = 0;
    Lufia2ExecutionResult result = Lufia2FieldEventTimerTick(memory, &cpu);
    failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                      bus->bytes[SLOT_TIMERS] == 0x82u,
                      "WAIT stores its two-tick delay with the armed bit");
    failures |= Check(Read16(bus, SLOT_POINTERS) == (uint16_t)(script + 2u) &&
                      bus->bytes[SLOT_POINTERS + 2u] == BANK,
                      "WAIT stores the pointer after its operand");

    result = Lufia2FieldEventTimerTick(memory, &cpu);
    failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                      bus->bytes[SLOT_TIMERS] == 0x81u &&
                      Read16(bus, SLOT_POINTERS) == (uint16_t)(script + 2u),
                      "first countdown tick does not resume the saved script");

    result = Lufia2FieldEventTimerTick(memory, &cpu);
    failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                      bus->bytes[SLOT_TIMERS] == 0u,
                      "second countdown tick resumes and executes END");
    failures |= Check(bus->timer_write_count == 5u &&
                      bus->timer_writes[0] == SLOT_TIMERS &&
                      bus->timer_values[0] == 0x80u &&
                      bus->timer_writes[1] == SLOT_TIMERS &&
                      bus->timer_values[1] == 0x82u &&
                      bus->timer_writes[2] == SLOT_TIMERS &&
                      bus->timer_values[2] == 0x81u &&
                      bus->timer_writes[3] == SLOT_TIMERS &&
                      bus->timer_values[3] == 0x80u &&
                      bus->timer_writes[4] == SLOT_TIMERS &&
                      bus->timer_values[4] == 0u,
                      "WAIT/END timer writes follow source order");
    failures |= Check(cpu.stack == 0x1ff0u,
                      "WAIT and resumed END restore the caller stack");
    if (failures)
        fprintf(stderr, "wait flow=%u pc=%06x timer=%02x pointer=%02x:%04x writes=%u\n",
                (unsigned)result.flow, (unsigned)result.pc,
                bus->bytes[SLOT_TIMERS], bus->bytes[SLOT_POINTERS + 2u],
                Read16(bus, SLOT_POINTERS), bus->timer_write_count);
    return failures;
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
    failures |= CheckSameTickSlotOrdering(&bus, &memory);
    failures |= CheckWaitResumePointer(&bus, &memory);
    if (failures) {
        free(bus.bytes);
        return 1;
    }
    puts("event timer tick dispatch checks: 18 passed (all eight due slots, same-tick cross-slot starts, WAIT resume)");
    free(bus.bytes);
    return 0;
}
