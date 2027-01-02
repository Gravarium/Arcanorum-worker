#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/system/boot.c"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, SRAM_FLAGS = 0x700000u, SRAM_MIRROR = 0x702000u };

typedef struct Bus {
    uint8_t *bytes;
    uint8_t mirror_aliases_flags;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if (bus->mirror_aliases_flags && address == SRAM_MIRROR)
        address = SRAM_FLAGS;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if (bus->mirror_aliases_flags && address == SRAM_MIRROR)
        address = SRAM_FLAGS;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int RunRespondingAlias(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u), .mirror_aliases_flags = 1u};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.bytes[SRAM_FLAGS] = 0xa5u;
    Lufia2CpuState cpu = {.accumulator_is_8_bit = 1u};
    const int okay = BootSaveMemoryResponds(&memory, &cpu) &&
        bus.bytes[SRAM_FLAGS] == 0xa5u && cpu.zero;
    free(bus.bytes);
    return okay;
}

static int RunNonresponding(uint8_t mirror, uint8_t expected_flags) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.bytes[SRAM_FLAGS] = 0xa5u;
    bus.bytes[SRAM_MIRROR] = mirror;
    Lufia2CpuState cpu = {.accumulator_is_8_bit = 1u};
    const int responds = BootSaveMemoryResponds(&memory, &cpu);
    const int okay = !responds && bus.bytes[SRAM_FLAGS] == expected_flags;
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!RunRespondingAlias() || !RunNonresponding(0x3cu, 0x00u) ||
        !RunNonresponding(0x00u, 0xa5u)) return 1;
    puts("boot SRAM mirror checks: passed (alias restores flags; first/second compare failures preserve source behavior)");
    return 0;
}
