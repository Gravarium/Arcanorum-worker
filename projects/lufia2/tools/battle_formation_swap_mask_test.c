#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_commands.c"

enum { BUS_SIZE = 1 << 24, FORMATION_COUNTER_ADDR = 0x7e09f2u,
       FORMATION_PICK_A_ADDR = 0x7e09f4u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int CheckMask(const Lufia2Memory *memory, Bus *bus, uint8_t mask) {
    Lufia2CpuState cpu = {0};
    uint32_t handoff = 0xdeadbeefu;
    unsigned first = 0xa5u;
    unsigned second = 0x5au;
    unsigned selected = 0u;
    unsigned position = 0u;
    unsigned remaining = 4u;
    uint8_t expected_counter = mask;
    bool boundary = false;
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus->bytes[FORMATION_COUNTER_ADDR] = mask;
    bus->bytes[FORMATION_PICK_A_ADDR] = 0xa5u;
    bus->bytes[FORMATION_PICK_A_ADDR + 1u] = 0x5au;

    while (selected < 2u) {
        const bool set = (expected_counter & 1u) != 0u;
        expected_counter >>= 1;
        if (set) {
            if (selected == 0u) first = position;
            else second = position;
            ++selected;
            ++position;
            continue;
        }
        ++position;
        if (--remaining == 0u) { boundary = true; break; }
    }

    const bool complete = BattlePickSwapMembers(&cpu, WramViewOfCaller(memory, &cpu),
                                                 &handoff);
    if (complete == boundary) return 0;
    if (boundary) {
        return handoff == 0x81c8bcu && cpu.y == selected &&
               cpu.accumulator == position && cpu.x == 0u && cpu.carry == 0u &&
               bus->bytes[FORMATION_COUNTER_ADDR] == expected_counter &&
               bus->bytes[FORMATION_PICK_A_ADDR] == first &&
               bus->bytes[FORMATION_PICK_A_ADDR + 1u] == second;
    }
    return handoff == 0xdeadbeefu && cpu.y == 0u && cpu.x == 0u &&
           bus->bytes[FORMATION_PICK_A_ADDR] == first &&
           bus->bytes[FORMATION_PICK_A_ADDR + 1u] == second;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned mask = 0u; mask < 256u; ++mask) {
        if (!CheckMask(&memory, &bus, (uint8_t)mask)) {
            fprintf(stderr, "formation swap mask mismatch: $%02X\n", mask);
            free(bus.bytes);
            return 1;
        }
    }
    free(bus.bytes);
    puts("battle formation swap mask: all 256 byte masks passed (first two picks, selection counter, and insufficient-selection handoff)");
    return 0;
}
