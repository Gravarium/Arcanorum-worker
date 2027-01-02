#include "core/cpu_internal.h"
#include "lufia2/object_script.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    EVENT_BASE = 0x7fd194u,
    EVENT_BASE_BANK = 0x7fd196u,
    EVENT_SLOT_TIMERS = 0x7fd18cu,
    EVENT_SLOT_POINTERS = 0x7fd134u,
    BANK = 0x90u,
    BASE = 0x9000u,
    LIST = 0x9100u,
    SCRIPT = 0x9200u,
    OBJECT_SCRIPT_POINTER = 0x7fdeeeu,
    OBJECT_SCRIPT = 0x7fd000u,
    OBJECT_OPCODE_TABLE = 0x83f2c8u,
    OBJECT_EVENT_SUBTABLE = 0x83f308u,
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
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}

static int Run(Bus *bus, const Lufia2Memory *memory,
               uint8_t opcode, uint16_t handler, uint8_t key) {
    for (unsigned i = 0u; i < BUS_SIZE; ++i) bus->bytes[i] = 0u;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    /* Load one object opcode at $7F:D000; the following zero despawns it. */
    Write(bus, DP_SLOT_RECORD_OFFSET, 0u);
    Write(bus, OBJECT_SCRIPT_POINTER, 0x00u);
    Write(bus, OBJECT_SCRIPT_POINTER + 1u, 0xd0u);
    Write(bus, OBJECT_SCRIPT_POINTER + 2u, 0x7fu);
    Write(bus, OBJECT_SCRIPT, opcode);
    Write(bus, OBJECT_SCRIPT + 1u, 0x00u);
    Write16(bus, OBJECT_OPCODE_TABLE, 0xe13du);
    Write16(bus, OBJECT_OPCODE_TABLE + 0x1cu, 0xed57u);
    Write16(bus, OBJECT_EVENT_SUBTABLE, handler);
    Write16(bus, OBJECT_EVENT_SUBTABLE + 2u, handler);
    Write16(bus, OBJECT_EVENT_SUBTABLE + 4u, handler);

    /* All three paths use a synthetic actor fine position and event list. */
    Write(bus, 0x7f0000u | WRAM_ACTOR_TILE_X, 4u);
    Write(bus, 0x7f0000u | WRAM_ACTOR_TILE_Y, 7u);
    Write16(bus, 0x7f0000u | WRAM_OBJECT_FINE_X, 0x0090u);
    Write16(bus, 0x7f0000u | WRAM_OBJECT_FINE_Y, 0x00e0u);
    Write16(bus, EVENT_BASE, BASE);
    Write(bus, EVENT_BASE_BANK, BANK);
    Write16(bus, ((uint32_t)BANK << 16) | BASE, 0x0100u);
    Write(bus, ((uint32_t)BANK << 16) | LIST, key);
    Write16(bus, ((uint32_t)BANK << 16) | (LIST + 1u), 0x0200u);
    Write(bus, ((uint32_t)BANK << 16) | (LIST + 3u), 0xffu);

    const Lufia2ExecutionResult result = Lufia2ObjectRunScript(memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x83e142u && result.dispatches == 2u &&
        Read(bus, EVENT_SLOT_TIMERS) == 0x81u &&
        Read16(bus, EVENT_SLOT_POINTERS) == SCRIPT &&
        Read(bus, EVENT_SLOT_POINTERS + 2u) == BANK &&
        cpu.program_bank == 0x83u && cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr,
            "object VM event opcode=$%02X: flow=%u pc=$%06X dispatches=%u timer=$%02X pointer=$%04X:$%02X PB=$%02X S=$%04X\n",
            opcode,
            result.flow, result.pc, result.dispatches,
            Read(bus, EVENT_SLOT_TIMERS), Read16(bus, EVENT_SLOT_POINTERS),
            Read(bus, EVENT_SLOT_POINTERS + 2u), cpu.program_bank, cpu.stack);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int leader = Run(&bus, &memory, 0xe0u, 0xe25eu, 0x09u);
    const int position = Run(&bus, &memory, 0xe1u, 0xeaa3u, 0x05u);
    const int mode = Run(&bus, &memory, 0xe2u, 0xeda8u, 0x0du);
    free(bus.bytes);
    if (!leader || !position || !mode) return 1;
    puts("object VM header events: E0/E1/E2 selected synthetic keys 9/5/13 and started the expected target");
    return 0;
}
