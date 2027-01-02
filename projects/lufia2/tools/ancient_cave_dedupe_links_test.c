#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/cave/ancient_cave.c"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    RANDOM_TABLE = 0x800521u,
    RANDOM_INDEX = 0x800559u,
    LINK_COUNT = 6u,
};

typedef struct Bus {
    uint8_t *bytes;
    uint16_t m7a;
    uint8_t m7b;
    bool m7a_high_next;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    const uint16_t reg = (uint16_t)address;
    if (reg == 0x2135u)
        return (uint8_t)(((uint32_t)bus->m7a * bus->m7b) >> 8);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    const uint16_t reg = (uint16_t)address;
    if (reg == 0x211bu) {
        if (bus->m7a_high_next)
            bus->m7a = (uint16_t)((bus->m7a & 0x00ffu) | ((uint16_t)value << 8));
        else
            bus->m7a = (uint16_t)((bus->m7a & 0xff00u) | value);
        bus->m7a_high_next = !bus->m7a_high_next;
    } else if (reg == 0x211cu) {
        bus->m7b = value;
    }
    bus->bytes[address & 0x00ffffffu] = value;
}

static int CheckSelection(Bus *bus, const Lufia2Memory *memory,
                          uint8_t first_draw, uint8_t second_draw,
                          uint8_t expected_first, uint8_t expected_second) {
    static const uint8_t links[LINK_COUNT] = {0x11u, 0x13u, 0x15u, 0x41u, 0x43u, 0x61u};
    static const uint8_t first_group[3] = {0x11u, 0x13u, 0x15u};
    static const uint8_t second_group[2] = {0x41u, 0x43u};
    memset(bus->bytes, 0, BUS_SIZE);
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->m7a_high_next = false;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    for (unsigned index = 0u; index < LINK_COUNT; ++index)
        bus->bytes[0x7ee6f1u + index] = links[index];
    bus->bytes[0x7ee6f1u + LINK_COUNT] = 0xabu;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x11u)] = 1u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x13u)] = 1u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x15u)] = 1u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x21u)] = 2u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x23u)] = 2u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x25u)] = 2u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x41u)] = 3u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x43u)] = 3u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x51u)] = 4u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x53u)] = 4u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x61u)] = 5u;
    bus->bytes[0x7e0000u | (CAVE_ROOM_GRID + 0x71u)] = 6u;
    bus->bytes[CAVE_DP_LINK_COUNT] = LINK_COUNT;
    bus->bytes[RANDOM_TABLE + 1u] = first_draw;
    bus->bytes[RANDOM_TABLE + 2u] = second_draw;
    bus->bytes[RANDOM_INDEX] = 0u;

    CaveDedupeLinks(memory, &cpu);

    unsigned first_kept = 0u;
    unsigned second_kept = 0u;
    unsigned singleton_kept = 0u;
    for (unsigned index = 0u; index < LINK_COUNT; ++index) {
        const uint8_t link = bus->bytes[0x7ee6f1u + index];
        if (link == expected_first) ++first_kept;
        if (link == expected_second) ++second_kept;
        if (link == 0x61u) ++singleton_kept;
        if (link != 0u && link != expected_first && link != expected_second && link != 0x61u) {
            fprintf(stderr, "unexpected retained link $%02X at slot %u\n", link, index);
            return 0;
        }
    }
    if (first_kept != 1u || second_kept != 1u || singleton_kept != 1u ||
        bus->bytes[0x7ee6f1u + LINK_COUNT] != 0xffu ||
        bus->bytes[RANDOM_INDEX] != 2u || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x83u) {
        fprintf(stderr, "link dedupe state mismatch: first=%u second=%u sentinel=$%02X rng=%u\n",
                first_kept, second_kept, bus->bytes[0x7ee6f1u + LINK_COUNT],
                bus->bytes[RANDOM_INDEX]);
        return 0;
    }
    for (unsigned index = 0u; index < 3u; ++index) {
        if (expected_first == first_group[index]) return 1;
    }
    for (unsigned index = 0u; index < 2u; ++index) {
        if (expected_second == second_group[index]) return 1;
    }
    return 0;
}

static int CheckFullRowStripePipeline(Bus *bus, const Lufia2Memory *memory,
                                      uint8_t first_draw, uint8_t second_draw,
                                      bool make_zero_pair_unmatched) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->m7a_high_next = false;
    for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell) {
        const unsigned row = cell >> 4u;
        bus->bytes[0x7fea00u + cell] = (uint8_t)(row % 2u + 1u);
    }
    bus->bytes[0x7fe6a9u] = 0x55u;
    bus->bytes[RANDOM_TABLE + 1u] = first_draw;
    bus->bytes[RANDOM_TABLE + 2u] = second_draw;
    bus->bytes[RANDOM_INDEX] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult linked =
        Lufia2CaveLinkRoomCells(memory, &cpu);
    if (linked.flow != LUFIA2_EXECUTION_RETURNED || linked.pc != 0x839b72u ||
        bus->bytes[0x2du] != 0xf0u || bus->bytes[0x2eu] != 0u ||
        cpu.program_bank != 0x83u || cpu.stack != 0x1ff0u) {
        fprintf(stderr, "full-row link build failed: flow=%u pc=$%06X count=$%02X%02X\n",
                linked.flow, linked.pc, bus->bytes[0x2eu], bus->bytes[0x2du]);
        return 0;
    }
    if (make_zero_pair_unmatched) {
        /* Link value zero is the empty-list marker; these cells have no link entry. */
        bus->bytes[0x7fea00u] = 3u;
    }
    CaveDedupeLinks(memory, &cpu);
    const unsigned count = bus->bytes[RANDOM_INDEX];
    const unsigned expected_count = first_draw == 128u && !make_zero_pair_unmatched ? 3u : 2u;
    uint8_t retained_forward = 0u;
    uint8_t retained_reverse = 0u;
    unsigned retained_total = 0u;
    for (unsigned index = 0u; index < 240u; ++index) {
        const uint8_t link = bus->bytes[0x7fe6f1u + index];
        if (!link) continue;
        ++retained_total;
        const uint8_t upper = bus->bytes[0x7fea00u + link];
        const uint8_t lower = bus->bytes[0x7fea00u + link + 0x10u];
        if (upper == 0x81u && lower == 0x82u)
            retained_forward = 1u;
        else if (upper == 0x82u && lower == 0x81u)
            retained_reverse = 1u;
        else {
            fprintf(stderr, "full-row dedupe retained invalid link $%02X: $%02X/$%02X\n",
                    link, upper, lower);
            return 0;
        }
    }
    if (retained_total != 2u || !retained_forward || !retained_reverse ||
        bus->bytes[0x7fe6f1u + 240u] != 0xffu || count != expected_count ||
        cpu.program_bank != 0x83u || cpu.data_bank != 0x7fu || cpu.stack != 0x1ff0u) {
        fprintf(stderr,
            "full-row dedupe failed: draws=$%02X/$%02X zero-pair-unmatched=%u retained=%u forward=%u reverse=%u sentinel=$%02X rng=%u\n",
                first_draw, second_draw,
                make_zero_pair_unmatched,
                retained_total, retained_forward, retained_reverse,
                bus->bytes[0x7fe6f1u + 240u], count);
        return 0;
    }
    return 1;
}

int main(void) {
    static const uint8_t first_draws[3] = {0u, 86u, 171u};
    static const uint8_t first_expected[3] = {0x11u, 0x13u, 0x15u};
    static const uint8_t second_draws[2] = {0u, 255u};
    static const uint8_t second_expected[2] = {0x41u, 0x43u};
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};

    unsigned checks = 0u;
    for (unsigned first = 0u; first < 3u; ++first) {
        for (unsigned second = 0u; second < 2u; ++second) {
            if (!CheckSelection(&bus, &memory, first_draws[first], second_draws[second],
                                first_expected[first], second_expected[second])) {
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    {
        static const uint8_t draws[3] = {0u, 128u, 255u};
        for (unsigned first = 0u; first < 3u; ++first) {
            for (unsigned second = 0u; second < 3u; ++second) {
                if (!CheckFullRowStripePipeline(&bus, &memory,
                                                draws[first], draws[second], false)) {
                    free(bus.bytes);
                    return 1;
                }
                ++checks;
                if (!CheckFullRowStripePipeline(&bus, &memory,
                                                draws[first], draws[second], true)) {
                    free(bus.bytes);
                    return 1;
                }
                ++checks;
            }
        }
    }
    printf("ancient cave link dedupe: %u checks passed (all 3x2 small-group choices plus nine RNG pairs through the 240-link row-stripe pipeline)\n",
           checks);
    free(bus.bytes);
    return 0;
}
