#include "core/cpu_internal.h"
#include "lufia2/field.h"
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
    EVENT_SLOT_PROBE_X = 0x7fd17cu,
    EVENT_SLOT_PROBE_Y = 0x7fd184u,
    ACTOR_SLOT = 5u,
    BANK = 0x90u,
    BASE = 0x9000u,
    LIST = 0x9100u,
    SCRIPT = 0x9200u,
    PROBE_X = 9u,
    PROBE_Y = 14u,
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

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.x = 0x55aau;
    cpu.y = 0x1234u;

    Write(&bus, DP_ACTOR_SLOT, ACTOR_SLOT);
    Write(&bus, (0x7f0000u | (WRAM_ACTOR_TILE_X + ACTOR_SLOT)), PROBE_X);
    Write(&bus, (0x7f0000u | (WRAM_ACTOR_TILE_Y + ACTOR_SLOT)), PROBE_Y);
    Write16(&bus, EVENT_BASE, BASE);
    Write(&bus, EVENT_BASE_BANK, BANK);
    Write16(&bus, ((uint32_t)BANK << 16) | BASE, 0x0100u);
    Write(&bus, ((uint32_t)BANK << 16) | LIST, 0x0eu);
    Write16(&bus, ((uint32_t)BANK << 16) | (LIST + 1u), 0x0200u);
    Write(&bus, ((uint32_t)BANK << 16) | (LIST + 3u), 0xffu);

    const Lufia2ExecutionResult result =
        Lufia2FieldStartObjectEvent(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x83f7f7u &&
        Read(&bus, EVENT_SLOT_TIMERS) == 0x81u &&
        Read16(&bus, EVENT_SLOT_POINTERS) == SCRIPT &&
        Read(&bus, EVENT_SLOT_POINTERS + 2u) == BANK &&
        Read(&bus, EVENT_SLOT_PROBE_X) == PROBE_X &&
        Read(&bus, EVENT_SLOT_PROBE_Y) == PROBE_Y &&
        cpu.program_bank == 0x83u && cpu.data_bank == 0x7fu &&
        cpu.stack == 0x1ff0u && cpu.y == 0x1234u;
    if (!ok) {
        fprintf(stderr,
            "object event start: flow=%u pc=$%06X timer=$%02X pointer=$%04X:$%02X probe=%u,%u PB/DB=$%02X/$%02X S=$%04X Y=$%04X\n",
            result.flow, result.pc, Read(&bus, EVENT_SLOT_TIMERS),
            Read16(&bus, EVENT_SLOT_POINTERS),
            Read(&bus, EVENT_SLOT_POINTERS + 2u),
            Read(&bus, EVENT_SLOT_PROBE_X), Read(&bus, EVENT_SLOT_PROBE_Y),
            cpu.program_bank, cpu.data_bank, cpu.stack, cpu.y);
    }
    free(bus.bytes);
    if (!ok) return 1;
    puts("object event start: actor tile probe and X=0/Y=$1C key $0E reached the expected synthetic event target");
    return 0;
}
