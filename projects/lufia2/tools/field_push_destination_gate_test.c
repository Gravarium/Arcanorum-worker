#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, PROBE_X = 0x8fu, PROBE_Y = 0x91u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static int Run(uint8_t actor_blocks, uint8_t expected_carry) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.accumulator = 0u; /* down */
    Write(&bus, PROBE_X, 4u);
    Write(&bus, PROBE_Y, 5u);
    Write(&bus, WRAM_FIELD_SECTION_WIDTH, 0u); /* synthetic zero product */
    Write16(&bus, 0x83fb1au, 0xfb22u); /* direction 0 -> $83:FB22 (Y+1) */
    Write(&bus, 0x7f0001u, 0u); /* flat initial/candidate height */
    for (uint16_t cell = 0u; cell < 0x1000u; ++cell)
        Write(&bus, WRAM_FIELD_MAP_ATTRIBUTES + cell, 0x80u);
    if (actor_blocks) {
        Write16(&bus, 0x7e0000u | (WRAM_OBJECT_STATE + 0x1fu), 0x0080u);
        Write16(&bus, WRAM_OBJECT_FINE_X + 0x3eu, 0x0040u);
        Write16(&bus, WRAM_OBJECT_FINE_Y + 0x3eu, 0x0060u);
    }

    const Lufia2ExecutionResult result = Lufia2FieldCanPushObject(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        cpu.carry == expected_carry && Read(&bus, PROBE_X) == 4u &&
        Read(&bus, PROBE_Y) == 6u && Read(&bus, 0x7fd2a4u) == 4u &&
        Read(&bus, 0x7fd2a5u) == 5u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x83u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr,
            "push destination actor=%u flow=%u carry=%u xy=%u,%u pc=$%06X\n",
            actor_blocks, result.flow, cpu.carry, Read(&bus, PROBE_X),
            Read(&bus, PROBE_Y), result.pc);
        fprintf(stderr, "table=$%02X%02X DP94=$%02X X=$%04X resume=$%06X stack=$%04X\n",
            Read(&bus, 0x83fb1bu), Read(&bus, 0x83fb1au),
            Read(&bus, 0x94u), cpu.x, cpu.resume_pc, cpu.stack);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    const unsigned passed = (unsigned)Run(0u, 1u) +
        (unsigned)Run(1u, 0u);
    if (passed != 2u) {
        fprintf(stderr, "push destination gate checks: %u/2 passed\n", passed);
        return 1;
    }
    printf("push destination gate checks: 2 passed (attribute bypass allowed; matching secondary actor rejected)\n");
    return 0;
}
