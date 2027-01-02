#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_targets.c"

enum { BUS_SIZE = 1 << 24, TARGET_MASK_DP = 0x27u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned selected = 0u; selected < 16u; ++selected) {
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x81u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        for (unsigned slot = 0u; slot < BATTLE_PARTY_TARGET_COUNT; ++slot) {
            const uint32_t record = (0x7e0000u | TARGET_PARTY_UNAVAILABLE) + slot * 4u;
            bus.bytes[record] = slot == 4u ? 0xffu : 0u;
            bus.bytes[record + 1u] = slot == 4u ? 0xffu :
                                       (uint8_t)((selected >> slot) & 1u ? 0xffu : 0u);
        }
        bus.bytes[(uint32_t)TARGET_MASK_DP] = 0xa5u;
        bus.bytes[0x7e0000u + WRAM_BATTLE_CURSOR_ENABLED] = 0xffu;
        bus.bytes[BATTLE_SPRITE_REBUILD_REQUEST] = 0u;

        TargetPublishSelectionMask(&memory, &cpu, TARGET_PARTY_UNAVAILABLE, 16u);
        const uint8_t actual = bus.bytes[TARGET_MASK_DP];
        if (actual != selected ||
            bus.bytes[0x7e0000u + WRAM_BATTLE_CURSOR_ENABLED] != 0u ||
            bus.bytes[BATTLE_SPRITE_REBUILD_REQUEST] != 0xffu) {
            fprintf(stderr, "party target mask mismatch: selected=$%X actual=$%02X expected=$%02X cursor=$%02X rebuild=$%02X\n",
                    selected, actual, selected,
                    bus.bytes[0x7e0000u + WRAM_BATTLE_CURSOR_ENABLED],
                    bus.bytes[BATTLE_SPRITE_REBUILD_REQUEST]);
            free(bus.bytes);
            return 1;
        }
    }
    free(bus.bytes);
    puts("party target mask publish: all 16 party subsets passed (slot bits preserved; unavailable Capsule suppressed)");
    return 0;
}
