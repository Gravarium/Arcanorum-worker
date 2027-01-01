#include "core/cpu_internal.h"
#include "lufia2/ancient_cave.h"
#include "cave/wram.h"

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
    bus->bytes[address & 0x00ffffffu] = value;
}

int main(void) {
    static const uint16_t offsets[] = {0u, 1u, 0x00feu, 0x00ffu,
                                       0x0100u, 0x01feu, 0x01ffu};
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned i = 0u; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
        const uint16_t offset = offsets[i];
        const uint16_t saved_y = (uint16_t)(0x4567u + i);
        const uint8_t link = (uint8_t)(0x20u + i);
        Write(&bus, 0x2du, (uint8_t)offset);
        Write(&bus, 0x2eu, (uint8_t)(offset >> 8));
        Write(&bus, 0x7f0000u | (CAVE_LINKS + offset), 0xa5u);
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x83u;
        cpu.data_bank = 0x7fu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.y = saved_y;
        cpu.accumulator = link;
        const Lufia2ExecutionResult result =
            Lufia2CaveAppendRoomLink(&memory, &cpu);
        ++checks;
        const uint16_t next = (uint16_t)(offset + 1u);
        if (result.flow != LUFIA2_EXECUTION_RETURNED ||
            result.pc != 0x839d45u || cpu.y != saved_y ||
            cpu.program_bank != 0x83u || cpu.stack != 0x1ff0u ||
            Read(&bus, 0x7f0000u | (CAVE_LINKS + offset)) != link ||
            Read(&bus, 0x2du) != (uint8_t)next ||
            Read(&bus, 0x2eu) != (uint8_t)(next >> 8)) {
            fprintf(stderr,
                    "link queue offset=$%04X returned flow=%u pc=$%06X y=$%04X next=$%02X%02X value=$%02X\n",
                    offset, result.flow, result.pc, cpu.y,
                    Read(&bus, 0x2eu), Read(&bus, 0x2du),
                    Read(&bus, 0x7f0000u | (CAVE_LINKS + offset)));
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    printf("ancient cave room-link queue: %u checks passed (append byte, 16-bit cursor increment, Y preservation, byte/page boundaries)\n",
           checks);
    free(bus.bytes);
    return 0;
}
