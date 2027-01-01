#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_scene_setup.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, ACTOR_SPRITES = 0x05d2u,
       DIRECT_PAGE = 0x7e0000u };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address;
}
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}
static uint8_t Direct(const Bus *bus, uint8_t address) {
    return bus->bytes[DIRECT_PAGE + address];
}

static int Run(uint8_t free_slot) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    for (unsigned slot = 0; slot < WRAM_UNK_7E05D2_COUNT; ++slot)
        bus.bytes[WRAM + ACTOR_SPRITES + slot] = 0x20u;
    if (free_slot < WRAM_UNK_7E05D2_COUNT)
        bus.bytes[WRAM + ACTOR_SPRITES + free_slot] = 0xffu;
    const Lufia2ExecutionResult result = Lufia2TextFindFreeActorSlot(&memory, &cpu);
    const int full = free_slot == WRAM_UNK_7E05D2_COUNT;
    const uint32_t expected_pc = full ? 0x80c1d6u : 0x80c1deu;
    int okay = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == expected_pc &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit &&
        cpu.carry == (uint8_t)full;
    if (full) {
        okay = okay && Direct(&bus, 0xa7u) == 0u && cpu.x == WRAM_UNK_7E05D2_COUNT;
    } else {
        okay = okay && Direct(&bus, 0xa7u) == free_slot && cpu.x == free_slot &&
            Direct(&bus, 0xa9u) == (uint8_t)(2u * free_slot) &&
            Direct(&bus, 0xaau) == 0u && Direct(&bus, 0xabu) == (uint8_t)(3u * free_slot) &&
            Direct(&bus, 0xacu) == 0u && Direct(&bus, 0xadu) == 0u;
    }
    if (!okay)
        fprintf(stderr, "slot=%u full=%d flow=%u pc=$%06X X=%u carry=%u DP[A7/A9/AB]=%02X/%02X/%02X S=$%04X\n",
                free_slot, full, result.flow, result.pc, cpu.x, cpu.carry,
                Direct(&bus, 0xa7u), Direct(&bus, 0xa9u), Direct(&bus, 0xabu), cpu.stack);
    free(bus.bytes);
    return okay;
}

int main(void) {
    for (uint8_t slot = 0u; slot < WRAM_UNK_7E05D2_COUNT; ++slot) {
        if (!Run(slot)) return 1;
    }
    if (!Run(WRAM_UNK_7E05D2_COUNT)) return 1;
    puts("text free actor slot: 41 cases passed (all 40 free positions; full-table carry path; 2x/3x offsets)");
    return 0;
}
