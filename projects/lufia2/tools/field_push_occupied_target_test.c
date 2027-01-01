#include "core/cpu_internal.h"
#include "field/event_script_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    bus->bytes[address] = value;
    if (address == 0x004203u) {
        const uint16_t product = (uint16_t)bus->bytes[0x004202u] * value;
        bus->bytes[0x004216u] = (uint8_t)product;
        bus->bytes[0x004217u] = (uint8_t)(product >> 8);
    }
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static int RunOccupiedSlot(uint8_t slot) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    /* Synthetic flat 16-cell map; the source's real map-height and map-cell
       helpers run against this controlled memory and SNES multiply model. */
    Write(&bus, WRAM_FIELD_SECTION_WIDTH, 16u);
    Write16(&bus, WRAM_FIELD_LAYER_TABLE_OFFSET, 0u);
    Write16(&bus, WRAM_FIELD_LAYER_CELL_BASE, 0u);
    Write(&bus, 0x7f0001u, 0u);
    Write16(&bus, 0x83fb1au, 0xfb22u); /* direction 0: Y + 1 */

    Write(&bus, EVENT_PUSH_OBJECT_INDEX, 0u);
    Write(&bus, WRAM_FIELD_PENDING_RECORD_X, 4u);
    Write(&bus, WRAM_FIELD_PENDING_RECORD_Y, 5u);
    Write(&bus, WRAM_FIELD_PENDING_OBJECT_RECORD, 0x10u);
    Write(&bus, 0x23u, 0u);
    Write(&bus, 0x22u, 3u);

    /* Each active secondary actor slot occupies the same destination tile. */
    Write(&bus, 0x7e0000u | (WRAM_OBJECT_STATE + slot), 0x80u);
    Write16(&bus, WRAM_OBJECT_FINE_X + 2u * slot, 4u << 4);
    Write16(&bus, WRAM_OBJECT_FINE_Y + 2u * slot, 6u << 4);

    const Lufia2ExecutionResult result =
        Lufia2FieldPushPendingObject(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80dd05u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        Read(&bus, WRAM_FIELD_PENDING_RECORD_X) == 4u &&
        Read(&bus, WRAM_FIELD_PENDING_RECORD_Y) == 5u &&
        Read(&bus, WRAM_ACTOR_TILE_X) == 0u &&
        Read(&bus, WRAM_ACTOR_TILE_Y) == 0u &&
        Read(&bus, WRAM_ACTOR_PRIMARY_TIMER) == 0u &&
        Read(&bus, EVENT_PUSH_OBJECT_ID) == 0u;
    if (!ok) {
        fprintf(stderr,
            "occupied push target: flow=%u pc=$%06X stack=$%04X PB=$%02X DB=$%02X pending=%u,%u actor=%u,%u timer=%u id=%u\n",
            result.flow, result.pc, cpu.stack, cpu.program_bank, cpu.data_bank,
            Read(&bus, WRAM_FIELD_PENDING_RECORD_X),
            Read(&bus, WRAM_FIELD_PENDING_RECORD_Y),
            Read(&bus, WRAM_ACTOR_TILE_X), Read(&bus, WRAM_ACTOR_TILE_Y),
            Read(&bus, WRAM_ACTOR_PRIMARY_TIMER), Read(&bus, EVENT_PUSH_OBJECT_ID));
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    for (uint8_t slot = 0u; slot < 32u; ++slot) {
        if (!RunOccupiedSlot(slot)) {
            fprintf(stderr, "occupied push target: failed for actor slot %u\n", slot);
            return 1;
        }
    }
    puts("occupied push target: 32 actual-source cases passed (every secondary slot blocks before actor claim/update)");
    return 0;
}
