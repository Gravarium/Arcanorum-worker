#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_scene_graphics.c"

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
                      ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}

static void InitCpu(Lufia2CpuState *cpu) {
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x80u;
    cpu->data_bank = 0x7eu;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;

    Write16(&bus, 0x7e0000u + WRAM_FIELD_MAP_ID, 2u);
    bus.bytes[0x7e0000u + WRAM_FIELD_MAP_FLAGS] = 0u;
    bus.bytes[0xcff81eu + 2u] = 7u;
    InitCpu(&cpu);
    SceneSelectTileset(&memory, &cpu);
    if (Read16(&bus, 0x54u) != 0x0152u || cpu.accumulator_is_8_bit != 1u) {
        fprintf(stderr, "FAIL normal tileset selector: resource=%04x M=%u\n",
                Read16(&bus, 0x54u), cpu.accumulator_is_8_bit);
        free(bus.bytes);
        return 1;
    }

    Write16(&bus, WRAM_CAVE_TILESET_RESOURCE, 0x2345u);
    bus.bytes[0x7e0000u + WRAM_FIELD_MAP_FLAGS] = 1u;
    InitCpu(&cpu);
    SceneSelectTileset(&memory, &cpu);
    if (Read16(&bus, 0x54u) != 0x2345u) {
        fprintf(stderr, "FAIL cave tileset selector: resource=%04x\n",
                Read16(&bus, 0x54u));
        free(bus.bytes);
        return 1;
    }

    bus.bytes[0x7e0000u + WRAM_FIELD_MAP_FLAGS] = 0u;
    bus.bytes[0xcffa08u + 2u] = 3u;
    Write16(&bus, 0xcffafau + 4u, 0xabcdu);
    InitCpu(&cpu);
    ScenePickPalette(&memory, &cpu);
    if (Read16(&bus, WRAM_FIELD_PALETTE_SOURCE) != 0xabcdu) {
        fprintf(stderr, "FAIL normal palette selector: source=%04x\n",
                Read16(&bus, WRAM_FIELD_PALETTE_SOURCE));
        free(bus.bytes);
        return 1;
    }

    bus.bytes[0x7e0000u + WRAM_FIELD_MAP_FLAGS] = 1u;
    Write16(&bus, WRAM_CAVE_PALETTE_SOURCE, 0xcafeu);
    InitCpu(&cpu);
    ScenePickPalette(&memory, &cpu);
    if (Read16(&bus, WRAM_FIELD_PALETTE_SOURCE) != 0xcafeu ||
        Read16(&bus, WRAM_FIELD_PALETTE_SKIP_BYTES) != 0x0030u) {
        fprintf(stderr, "FAIL cave palette selector: source=%04x skip=%04x\n",
                Read16(&bus, WRAM_FIELD_PALETTE_SOURCE),
                Read16(&bus, WRAM_FIELD_PALETTE_SKIP_BYTES));
        free(bus.bytes);
        return 1;
    }

    bus.bytes[0x7e0000u + WRAM_FIELD_MAP_FLAGS] = 1u;
    Write16(&bus, WRAM_FIELD_AUXILIARY_TABLE_OFFSET, 0x1234u);
    Write16(&bus, WRAM_FIELD_PALETTE_SKIP_BYTES, 0x5678u);
    bus.bytes[0x28u] = 0xaau;
    bus.bytes[0x29u] = 0xbbu;
    InitCpu(&cpu);
    Lufia2ExecutionResult result = LoadAuxiliaryGraphics(&memory, &cpu, NULL, NULL);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80f2b6u ||
        Read16(&bus, WRAM_FIELD_AUXILIARY_TABLE_OFFSET) != 0xffffu ||
        Read16(&bus, WRAM_FIELD_PALETTE_SKIP_BYTES) != 0x0030u ||
        bus.bytes[0x28u] != 0u || bus.bytes[0x29u] != 0u) {
        fprintf(stderr, "FAIL cave auxiliary reset: flow=%u pc=%06x table=%04x "
                "skip=%04x aux=%02x%02x\n", result.flow, result.pc,
                Read16(&bus, WRAM_FIELD_AUXILIARY_TABLE_OFFSET),
                Read16(&bus, WRAM_FIELD_PALETTE_SKIP_BYTES),
                bus.bytes[0x29u], bus.bytes[0x28u]);
        free(bus.bytes);
        return 1;
    }

    free(bus.bytes);
    puts("scene graphics selector checks: 5 passed (normal/cave tileset and palette; cave auxiliary reset)");
    return 0;
}
