#include "lufia2/ancient_cave.h"
#include "cave/cave_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    BLOCK_TABLE = 0x93d69bu,
    TILE_SOURCE = 0x7e400au,
    UPPER_SOURCE = 0x7e4fceu,
    LOWER_DEST = 0x7f000au,
    UPPER_DEST = 0x7f3f0eu,
};
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}
static void WriteWord(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}
static uint16_t ReadWord(Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}
static int Expect(Bus *bus, uint32_t address, uint16_t expected, const char *label) {
    const uint16_t actual = ReadWord(bus, address);
    if (actual == expected) return 1;
    fprintf(stderr, "%s at $%06X: got=$%04X expected=$%04X\n",
            label, address, actual, expected);
    return 0;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint8_t block = 2u;
    const uint16_t data_offset = 0x0020u;
    const uint16_t start_y = 0x0110u;
    const uint32_t descriptor = BLOCK_TABLE + (uint32_t)block * 4u;
    WriteWord(&bus, descriptor, data_offset);
    bus.bytes[descriptor + 2u] = 2u;
    bus.bytes[descriptor + 3u] = 2u;

    WriteWord(&bus, TILE_SOURCE + 0x20u, 0x1234u);
    WriteWord(&bus, TILE_SOURCE + 0x22u, 0u);
    WriteWord(&bus, TILE_SOURCE + 0x80u, 0xabcdu);
    WriteWord(&bus, TILE_SOURCE + 0x82u, 0u);
    WriteWord(&bus, UPPER_SOURCE + 0x20u, 0x0456u);
    WriteWord(&bus, UPPER_SOURCE + 0x22u, 0xdeadu);
    WriteWord(&bus, UPPER_SOURCE + 0x80u, 0u);
    WriteWord(&bus, UPPER_SOURCE + 0x82u, 0x8001u);

    WriteWord(&bus, LOWER_DEST + start_y, 0xeeeeu);
    WriteWord(&bus, LOWER_DEST + start_y + 2u, 0xaaaau);
    WriteWord(&bus, LOWER_DEST + start_y + 0xc0u, 0xbbbbu);
    WriteWord(&bus, LOWER_DEST + start_y + 0xc2u, 0xccccu);
    WriteWord(&bus, UPPER_DEST + start_y, 0x1111u);
    WriteWord(&bus, UPPER_DEST + start_y + 2u, 0x2222u);
    WriteWord(&bus, UPPER_DEST + start_y + 0xc0u, 0x3333u);
    WriteWord(&bus, UPPER_DEST + start_y + 0xc2u, 0x4444u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.x = 0x5a5au;
    cpu.y = start_y;
    cpu.accumulator_is_8_bit = 1u;
    Write(&bus, 0x22u, block);
    Lufia2CaveDrawBlock(&memory, &cpu, 0x9daeu);

    if (cpu.stack != 0x1ff0u || cpu.x != 0x00e0u || cpu.y != 0x0290u) {
        fprintf(stderr, "block return X=$%04X S=$%04X Y=$%04X\n", cpu.x, cpu.stack, cpu.y);
        free(bus.bytes);
        return 1;
    }
    if (
        !Expect(&bus, LOWER_DEST + start_y, 0x1234u, "lower tile write") ||
        !Expect(&bus, LOWER_DEST + start_y + 2u, 0xaaaau, "lower zero skip") ||
        !Expect(&bus, LOWER_DEST + start_y + 0xc0u, 0xabcdu, "lower second row") ||
        !Expect(&bus, LOWER_DEST + start_y + 0xc2u, 0xccccu, "lower second-row zero skip") ||
        !Expect(&bus, UPPER_DEST + start_y, 0x0456u, "upper tile write") ||
        !Expect(&bus, UPPER_DEST + start_y + 2u, 0xdeadu, "upper second tile") ||
        !Expect(&bus, UPPER_DEST + start_y + 0xc0u, 0x3333u, "upper zero skip") ||
        !Expect(&bus, UPPER_DEST + start_y + 0xc2u, 0x8001u, "upper second-row tile")) {
        free(bus.bytes);
        return 1;
    }
    printf("ancient cave draw block: 10 checks passed (descriptor, 2x2 two-layer writes, zero skips, row strides, X/stack)\n");
    free(bus.bytes);
    return 0;
}
