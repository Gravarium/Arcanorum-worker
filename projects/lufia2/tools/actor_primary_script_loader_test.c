#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lufia2/actor.h"
#include "system/wram.h"

enum {
    BUS_SIZE = 1 << 24,
    ACTOR_SLOT = 6,
    RECORD_OFFSET = ACTOR_SLOT * 3,
    TABLE = 0x91a1d4u,
    TABLE_BASE = 0xa1d4u,
    SELECTOR_COUNT = 256
};

typedef struct Bus {
    uint8_t *bytes;
    uint32_t last_read;
    uint32_t last_table_read;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    bus->last_read = address & 0x00ffffffu;
    if ((bus->last_read >> 16u) == 0x91u)
        bus->last_table_read = bus->last_read;
    return bus->bytes[bus->last_read];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t accumulator_high, uint16_t direct_page,
                   uint8_t selector,
                   unsigned *checks) {
    Lufia2CpuState cpu;
    const uint16_t effective_index =
        (uint16_t)((direct_page & 0xff00u) | (uint8_t)(selector << 1u));
    const uint16_t source = (uint16_t)(0xf101u +
                                       (uint16_t)(effective_index * 0x1397u));
    const uint16_t expected = (uint16_t)(source + TABLE_BASE);
    const uint32_t entry = TABLE + effective_index;
    const uint32_t output = WRAM_ACTOR_PRIMARY_SCRIPT + RECORD_OFFSET;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.direct_page = direct_page;
    cpu.accumulator = (uint16_t)((uint16_t)accumulator_high << 8u);
    cpu.y = 0x5a5au;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    bus->bytes[(uint16_t)(direct_page + DP_ACTOR_SLOT)] = ACTOR_SLOT;
    bus->bytes[(uint16_t)(direct_page + DP_SLOT_RECORD_OFFSET)] = RECORD_OFFSET;
    bus->bytes[(uint16_t)(direct_page + DP_SLOT_RECORD_OFFSET + 1u)] = 0u;
    bus->bytes[0x7e070au + ACTOR_SLOT] = selector;
    bus->bytes[entry] = (uint8_t)source;
    bus->bytes[entry + 1u] = (uint8_t)(source >> 8u);
    bus->bytes[output] = 0xacu;
    bus->bytes[output + 1u] = 0xadu;
    bus->bytes[output + 2u] = 0xaeu;

    Lufia2ActorLoadPrimaryScript(memory, &cpu);

    if (bus->bytes[output] != (uint8_t)expected ||
        bus->bytes[output + 1u] != (uint8_t)(expected >> 8u) ||
        bus->bytes[output + 2u] != 0x91u ||
        bus->bytes[output - 1u] != 0u ||
        bus->bytes[output + 3u] != 0u ||
        cpu.program_bank != 0x83u || cpu.data_bank != 0x7eu ||
        cpu.direct_page != direct_page || cpu.stack != 0x1ff0u ||
        cpu.y != 0x5a5au ||
        !cpu.accumulator_is_8_bit || cpu.index_is_8_bit ||
        cpu.x != RECORD_OFFSET) {
        fprintf(stderr,
                "Ahi=%02x D=%04x selector=%02x index=%04x entry=%06x source=%04x row=%02x%02x last=%06x tbl=%06x: output=%02x %02x %02x expected=%04x bank=%02x\n",
                accumulator_high, direct_page, selector, effective_index,
                entry,
                source, bus->bytes[entry + 1u], bus->bytes[entry],
                bus->last_read,
                bus->last_table_read,
                bus->bytes[output], bus->bytes[output + 1u],
                bus->bytes[output + 2u], expected, cpu.data_bank);
        return 0;
    }
    ++*checks;
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;

    for (unsigned selector = 0u; selector < SELECTOR_COUNT; ++selector)
        if (!RunCase(&bus, &memory, 0u, 0u, (uint8_t)selector, &checks))
            return 1;
    for (unsigned i = 0u; i < 4u; ++i) {
        static const uint8_t high_bytes[] = {0x01u, 0x12u, 0x80u, 0xffu};
        static const uint8_t selectors[] = {0x20u, 0x7fu, 0x00u, 0xffu};
        if (!RunCase(&bus, &memory, high_bytes[i], 0u, selectors[i], &checks))
            return 1;
    }
    for (unsigned i = 0u; i < 4u; ++i) {
        static const uint16_t direct_pages[] = {0x0100u, 0x1200u, 0x8000u, 0xff00u};
        static const uint8_t selectors[] = {0x20u, 0x7fu, 0x80u, 0xffu};
        if (!RunCase(&bus, &memory, 0xa5u, direct_pages[i], selectors[i], &checks))
            return 1;
    }

    printf("actor primary-script loader: %u synthetic cases passed "
           "(256 selector bytes, four A-high probes, four D-high probes, pointer and CPU state)\n",
           checks);
    free(bus.bytes);
    return 0;
}
