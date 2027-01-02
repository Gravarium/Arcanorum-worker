#include "lufia2/ancient_cave.h"
#include "cave/cave_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, UPPER_TILE_BASE = 0x7e3f0eu };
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
int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned input = 0u; input <= 0xffffu; ++input) {
        const uint16_t y = (uint16_t)(input * 257u);
        const uint32_t address = UPPER_TILE_BASE + y;
        const uint16_t original = (uint16_t)((input * 109u) ^ 0xd5a5u);
        const uint16_t expected = (uint16_t)((original & 0xfc00u) | (input & 0x03ffu));
        WriteWord(&bus, address, original);
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x83u;
        cpu.data_bank = 0x7eu;
        cpu.stack = 0x1ff0u;
        cpu.x = (uint16_t)(0xa55au ^ input);
        cpu.y = y;
        cpu.accumulator = (uint16_t)input;
        cpu.accumulator_is_8_bit = 0u;
        Lufia2CaveSetUpperTile(&memory, &cpu, 0x9d54u);
        if (ReadWord(&bus, address) != expected || cpu.y != y ||
            cpu.x != (uint16_t)(0xa55au ^ input) || cpu.stack != 0x1ff0u) {
            fprintf(stderr,
                    "upper tile input=$%04X Y=$%04X original=$%04X got=$%04X expected=$%04X X=$%04X S=$%04X\n",
                    input, y, original, ReadWord(&bus, address), expected,
                    cpu.x, cpu.stack);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    printf("ancient cave upper tile: %u checks passed (all 16-bit tile indices, preserved attribute bits, Y/X/stack)\n", checks);
    free(bus.bytes);
    return 0;
}
