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
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if (address == 0x004203u) { /* WRMPYB: complete the SNES 8x8 product. */
        const uint16_t product = (uint16_t)bus->bytes[0x004202u] * value;
        bus->bytes[0x004216u] = (uint8_t)product;
        bus->bytes[0x004217u] = (uint8_t)(product >> 8);
    }
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static int Run(uint8_t actor_blocks, uint8_t attribute_fill,
               uint8_t metatile_attribute, uint8_t target_height,
               uint8_t direction, uint8_t pending_mode,
               uint8_t expected_carry) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.accumulator = direction;
    Write(&bus, PROBE_X, 4u);
    Write(&bus, PROBE_Y, 5u);
    Write(&bus, WRAM_FIELD_SECTION_WIDTH, 16u); /* synthetic 16-cell row */
    Write16(&bus, 0x83fb1au, 0xfb22u); /* direction 0 -> Y+1 */
    Write16(&bus, 0x83fb1eu, 0xfb28u); /* direction 4 -> Y-1 */
    Write16(&bus, 0x83d8a3u, 0xd8abu); /* direction 0 collision body */
    Write16(&bus, 0x83d8a7u, 0xd8abu); /* direction 4 fixture body */
    Write(&bus, 0x7f0001u, 0u); /* flat initial/candidate height */
    Write16(&bus, WRAM_FIELD_METATILE_ATTRIBUTE_BASE, 0x3000u);
    Write(&bus, 0x7f3001u, metatile_attribute);
    Write(&bus, 0x7f3002u, 9u); /* synthetic pending-tile attribute */
    for (uint16_t cell = 0u; cell < 0x1000u; ++cell)
        Write(&bus, WRAM_FIELD_MAP_ATTRIBUTES + cell, attribute_fill);
    for (uint16_t cell = 0u; cell < 0x1000u; ++cell) {
        Write(&bus, 0x7f0000u + 2u * cell, 1u); /* synthetic metatile ID */
        Write(&bus, 0x7f0001u + 2u * cell, 0u);
    }
    /* Origin (4,5) and destination (4,6) use offsets 168 and 200. */
    Write(&bus, 0x7f00c9u, target_height);
    if (pending_mode) {
        const uint8_t type = pending_mode == 2u ? 1u : 0u;
        if (pending_mode == 3u) Write(&bus, 0x7f3002u, 7u);
        Write(&bus, WRAM_FIELD_PENDING_RECORD_X, 4u);
        Write(&bus, WRAM_FIELD_PENDING_RECORD_Y, 5u);
        Write(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD, type);
        Write(&bus, 0x7fd7fcu, 1u); /* type 0 selects pending-tile rule */
        Write16(&bus, WRAM_FIELD_PENDING_OBJECT_TILES, 2u);
    }
    if (actor_blocks) {
        Write16(&bus, 0x7e0000u | (WRAM_OBJECT_STATE + 0x1fu), 0x0080u);
        Write16(&bus, WRAM_OBJECT_FINE_X + 0x3eu, 0x0040u);
        Write16(&bus, WRAM_OBJECT_FINE_Y + 0x3eu, 0x0060u);
    }

    const Lufia2ExecutionResult result = Lufia2FieldCanPushObject(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        cpu.carry == expected_carry && Read(&bus, PROBE_X) == 4u &&
        Read(&bus, PROBE_Y) == (direction == 4u ? 5u : 6u) && Read(&bus, 0x7fd2a4u) == 4u &&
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
    const unsigned passed = (unsigned)Run(0u, 0x80u, 0u, 0u, 0u, 0u, 1u) +
        (unsigned)Run(1u, 0x80u, 0u, 0u, 0u, 0u, 0u) +
        (unsigned)Run(0u, 0u, 1u, 0u, 0u, 0u, 1u) +
        (unsigned)Run(0u, 0u, 9u, 0u, 0u, 0u, 1u) +
        (unsigned)Run(0u, 0u, 7u, 0u, 0u, 0u, 0u) +
        (unsigned)Run(0u, 1u, 1u, 0u, 0u, 0u, 0u);
    const unsigned height_mismatch = (unsigned)Run(0u, 0u, 1u, 0x40u, 0u, 0u, 0u);
    const unsigned pending_tile = (unsigned)Run(0u, 0u, 0u, 0u, 4u, 1u, 1u);
    const unsigned missing_pending = (unsigned)Run(0u, 0u, 0u, 0u, 4u, 0u, 1u);
    const unsigned unmatched_type = (unsigned)Run(0u, 0u, 0u, 0u, 4u, 2u, 1u);
    const unsigned blocked_pending_tile = (unsigned)Run(0u, 0u, 0u, 0u, 4u, 3u, 0u);
    if (passed + height_mismatch + pending_tile + missing_pending + unmatched_type + blocked_pending_tile != 11u) {
        fprintf(stderr, "push destination gate checks: %u/11 passed\n",
                passed + height_mismatch + pending_tile + missing_pending + unmatched_type + blocked_pending_tile);
        return 1;
    }
    printf("push destination gate checks: 11 passed (attribute bypass, actor rejection, tile 1/9 acceptance, tile rejection, blocked collision, height mismatch, pending tile allow/reject, missing pending slot, unmatched pending type)\n");
    return 0;
}
