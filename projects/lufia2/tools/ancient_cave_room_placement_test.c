#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/cave/ancient_cave.c"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, RANDOM_TABLE = 0x800521u, RANDOM_INDEX = 0x800559u };
typedef struct Bus { uint8_t *bytes; uint16_t m7a; uint8_t m7b; bool high; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x2135u)
        return (uint8_t)(((uint32_t)bus->m7a * bus->m7b) >> 8);
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x211bu) {
        if (bus->high) bus->m7a = (uint16_t)((bus->m7a & 0x00ffu) | ((uint16_t)value << 8));
        else bus->m7a = (uint16_t)((bus->m7a & 0xff00u) | value);
        bus->high = !bus->high;
    } else if ((address & 0xffffu) == 0x211cu) bus->m7b = value;
    bus->bytes[address & 0x00ffffffu] = value;
}

static void PutRoom(uint8_t expected[256], uint8_t room_id, uint8_t column,
                    uint8_t row, uint8_t width, uint8_t height) {
    for (uint8_t dy = 0u; dy < height; ++dy)
        for (uint8_t dx = 0u; dx < width; ++dx)
            expected[((unsigned)(row + dy) << 4) | (column + dx)] = room_id;
}

static int CheckScenario(Bus *bus, const Lufia2Memory *memory, uint8_t random_byte,
                         uint8_t expected_count, uint8_t expected_tallest,
                         uint8_t expected_cursor_column, uint8_t expected_cursor_row,
                         uint8_t expected_rng, const uint8_t expected_grid[256]) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->high = false;
    for (unsigned i = 1u; i < 55u; ++i) bus->bytes[RANDOM_TABLE + i] = random_byte;
    bus->bytes[RANDOM_INDEX] = 0u;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.accumulator = 0u;
    CavePlaceRooms(memory, &cpu);

    if (cpu.stack != 0x1ff0u || cpu.data_bank != 0x83u ||
        bus->bytes[0x56u] != expected_count ||
        bus->bytes[0x63u] != expected_tallest ||
        bus->bytes[0x5au] != expected_cursor_column ||
        bus->bytes[0x5bu] != expected_cursor_row ||
        bus->bytes[RANDOM_INDEX] != expected_rng) {
        fprintf(stderr,
                "room placement state mismatch: count=%u tallest=%u cursor=(%u,%u) rng=%u DB=$%02X\n",
                bus->bytes[0x56u], bus->bytes[0x63u], bus->bytes[0x5au],
                bus->bytes[0x5bu], bus->bytes[RANDOM_INDEX], cpu.data_bank);
        return 0;
    }
    for (unsigned i = 0u; i < 256u; ++i) {
        const uint8_t actual = bus->bytes[0x7fea00u + i];
        if (actual != expected_grid[i]) {
            fprintf(stderr, "room grid[$%02X]=$%02X expected=$%02X dp(room=%u,%u size=%ux%u cursor=%u,%u)\n",
                    i, actual, expected_grid[i], bus->bytes[0x26u], bus->bytes[0x27u],
                    bus->bytes[0x24u], bus->bytes[0x25u], bus->bytes[0x5au], bus->bytes[0x5bu]);
            return 0;
        }
    }
    return 1;
}

static int CheckPlacedRoomLinkPipeline(Bus *bus, const Lufia2Memory *memory,
                                       uint8_t random_byte, uint8_t *room_count,
                                       uint8_t *link_count, uint8_t *retained_count,
                                       uint8_t *dedupe_draws,
                                       uint8_t *expected_duplicate_groups) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->high = false;
    for (unsigned i = 1u; i < 55u; ++i)
        bus->bytes[RANDOM_TABLE + i] = random_byte;
    bus->bytes[RANDOM_INDEX] = 0u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    CavePlaceRooms(memory, &cpu);
    CaveLinkFloor(memory, &cpu);
    const unsigned links = bus->bytes[0x2du] | ((unsigned)bus->bytes[0x2eu] << 8u);
    uint8_t pair_upper[256] = {0};
    uint8_t pair_lower[256] = {0};
    uint8_t pair_counts[256] = {0};
    unsigned pair_count = 0u;
    for (unsigned i = 0u; i < links; ++i) {
        const uint8_t link = bus->bytes[0x7fe6f1u + i];
        if (!link) continue;
        const uint8_t upper = bus->bytes[0x7fea00u + link];
        const uint8_t lower = bus->bytes[0x7fea00u + link + 0x10u];
        unsigned pair = 0u;
        while (pair < pair_count &&
               (pair_upper[pair] != upper || pair_lower[pair] != lower))
            ++pair;
        if (pair == pair_count) {
            pair_upper[pair] = upper;
            pair_lower[pair] = lower;
            ++pair_count;
        }
        ++pair_counts[pair];
    }
    unsigned duplicate_groups = 0u;
    for (unsigned i = 0u; i < pair_count; ++i)
        duplicate_groups += pair_counts[i] > 1u;
    const uint8_t rng_before_dedupe = bus->bytes[RANDOM_INDEX];
    CaveDedupeLinks(memory, &cpu);
    const uint8_t rng_after_dedupe = bus->bytes[RANDOM_INDEX];
    *dedupe_draws = (uint8_t)((rng_after_dedupe + 55u - rng_before_dedupe) % 55u);
    *expected_duplicate_groups = (uint8_t)duplicate_groups;

    unsigned retained = 0u;
    for (unsigned i = 0u; i < links; ++i)
        retained += bus->bytes[0x7fe6f1u + i] != 0u;
    *room_count = bus->bytes[0x56u];
    *link_count = (uint8_t)links;
    *retained_count = (uint8_t)retained;
    return links <= 255u && bus->bytes[0x7fe6f1u + links] == 0xffu &&
           cpu.stack == 0x1ff0u && cpu.program_bank == 0x83u &&
           cpu.data_bank == 0x7fu;
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    uint8_t expected[256] = {0};

    /* Raw $FF gives row offset +1, width/height 4, then row cursor 5. */
    PutRoom(expected, 1u, 1u, 5u, 4u, 4u);
    PutRoom(expected, 2u, 1u, 10u, 4u, 4u);
    if (!CheckScenario(&bus, &memory, 0xffu, 2u, 4u, 1u, 19u, 30u, expected)) {
        free(bus.bytes);
        return 1;
    }

    memset(expected, 0, sizeof(expected));
    /* Raw zero expands 1x1 rooms to width two; the eighth accepted count
       returns before filling, leaving exactly the first seven rectangles. */
    PutRoom(expected, 1u, 1u, 3u, 2u, 1u);
    PutRoom(expected, 2u, 3u, 3u, 2u, 1u);
    PutRoom(expected, 3u, 5u, 3u, 2u, 1u);
    PutRoom(expected, 4u, 7u, 3u, 2u, 1u);
    PutRoom(expected, 5u, 1u, 5u, 2u, 1u);
    PutRoom(expected, 6u, 3u, 5u, 2u, 1u);
    PutRoom(expected, 7u, 5u, 5u, 2u, 1u);
    if (!CheckScenario(&bus, &memory, 0u, 8u, 1u, 7u, 6u, 42u, expected)) {
        free(bus.bytes);
        return 1;
    }

    unsigned multi_link_layouts = 0u;
    unsigned duplicate_pruned_layouts = 0u;
    unsigned extra_draw_layouts = 0u;
    unsigned maximum_links = 0u;
    for (unsigned draw = 0u; draw < 256u; ++draw) {
        uint8_t rooms = 0u;
        uint8_t links = 0u;
        uint8_t retained = 0u;
        uint8_t dedupe_draws = 0u;
        uint8_t expected_duplicate_groups = 0u;
        if (!CheckPlacedRoomLinkPipeline(&bus, &memory, (uint8_t)draw,
                                         &rooms, &links, &retained, &dedupe_draws,
                                         &expected_duplicate_groups)) {
            fprintf(stderr, "placed-room link pipeline failed at draw $%02X\n", draw);
            free(bus.bytes);
            return 1;
        }
        (void)rooms;
        multi_link_layouts += links > 1u;
        duplicate_pruned_layouts += retained < links;
        extra_draw_layouts += dedupe_draws > expected_duplicate_groups;
        if (links > maximum_links) maximum_links = links;
    }

    printf("ancient cave room placement: 514 grid checks passed; 256 composed constant-RNG layouts passed (multi-link=%u, pruned=%u, extra-dedupe-draw=%u, max-links=%u)\n",
           multi_link_layouts, duplicate_pruned_layouts, extra_draw_layouts,
           maximum_links);
    free(bus.bytes);
    return 0;
}
