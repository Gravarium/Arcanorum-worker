#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/dp_scratch.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, ACTOR_COUNT = 40, EXPECT_X = 9, EXPECT_Y = 11 };
enum { WRAM_BANK = 0x7e0000u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}
static int CheckCandidate(Bus *bus, const Lufia2Memory *memory, uint8_t slot) {
    for (uint8_t i = 0u; i < ACTOR_COUNT; ++i) {
        Write(bus, WRAM_BANK | (WRAM_ACTOR_STATE + i), 0u);
        Write(bus, WRAM_BANK | (WRAM_UNK_7E05D2 + i), 0u);
        Write(bus, WRAM_BANK | (WRAM_ACTOR_FLAGS + i), 0u);
        Write(bus, WRAM_BANK | (WRAM_ACTOR_TILE_X + i), 0u);
        Write(bus, WRAM_BANK | (WRAM_ACTOR_TILE_Y + i), 0u);
        Write(bus, WRAM_ACTOR_PRIMARY_TIMER + i, 0u);
    }
    Write(bus, WRAM_BANK | (WRAM_ACTOR_STATE + slot), 0x04u);
    Write(bus, WRAM_BANK | (WRAM_UNK_7E05D2 + slot), 0xffu);
    Write(bus, WRAM_BANK | WRAM_ACTOR_TILE_X, EXPECT_X);
    Write(bus, WRAM_BANK | WRAM_ACTOR_TILE_Y, EXPECT_Y);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2FieldClaimActor(memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x83c160u && Read(bus, DP_ACTOR_SLOT) == slot &&
        Read(bus, WRAM_FIELD_CLAIMED_ACTOR_IDS) == slot &&
        Read(bus, WRAM_BANK | (WRAM_UNK_7E05D2 + slot)) == 0xfeu &&
        Read(bus, WRAM_BANK | (WRAM_ACTOR_STATE + slot)) == 0x22u &&
        Read(bus, WRAM_BANK | (WRAM_ACTOR_FLAGS + slot)) == 0x10u &&
        Read(bus, WRAM_BANK | (WRAM_ACTOR_TILE_X + slot)) == EXPECT_X &&
        Read(bus, WRAM_BANK | (WRAM_ACTOR_TILE_Y + slot)) == EXPECT_Y &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x83u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr,
            "claim slot %u: flow=%u pc=$%06X DPslot=%u ID=%u reservation=%u state=$%02X flags=$%02X tile=%u,%u stack=$%04X\n",
            slot, result.flow, result.pc, Read(bus, DP_ACTOR_SLOT),
            Read(bus, WRAM_FIELD_CLAIMED_ACTOR_IDS),
            Read(bus, WRAM_BANK | (WRAM_UNK_7E05D2 + slot)),
            Read(bus, WRAM_BANK | (WRAM_ACTOR_STATE + slot)),
            Read(bus, WRAM_BANK | (WRAM_ACTOR_FLAGS + slot)),
            Read(bus, WRAM_BANK | (WRAM_ACTOR_TILE_X + slot)),
            Read(bus, WRAM_BANK | (WRAM_ACTOR_TILE_Y + slot)), cpu.stack);
    }
    return ok;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (uint8_t slot = 0u; slot < ACTOR_COUNT; ++slot) {
        if (!CheckCandidate(&bus, &memory, slot)) {
            free(bus.bytes);
            return 1;
        }
    }
    free(bus.bytes);
    puts("field actor claim: 40 actual-source cases passed (each free slot selected and initialized)");
    return 0;
}
