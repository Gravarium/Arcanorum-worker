#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_scene_graphics.c"

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus {
    uint8_t *bytes;
    const Lufia2Memory *memory;
    unsigned load_calls;
    uint16_t resources[2];
    uint16_t destinations[2];
} Bus;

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

static uint8_t ReturnResource(void *context, Lufia2CpuState *cpu,
                              uint32_t target, uint32_t site, uint8_t frame) {
    Bus *bus = context;
    const unsigned call = bus->load_calls++;
    if (target != 0x808e9du || call >= 2u) return 0u;
    bus->resources[call] = Read16(bus, 0x54u);
    bus->destinations[call] = Read16(bus, 0x60u);
    if (call == 0u) Write16(bus, 0x7ec000u, 0x1234u);
    if (frame == 3u) SimulateRtlFrame(bus->memory, cpu);
    else SimulateRtsFrame(bus->memory, cpu);
    (void)site;
    return 1u;
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.memory = &memory;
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

    bus.bytes[0x7e0000u + WRAM_FIELD_MAP_FLAGS] = 0u;
    Write16(&bus, 0x7e0000u + WRAM_FIELD_MAP_ID, 2u);
    bus.bytes[0xcff90eu + 2u] = 1u;
    bus.bytes[0xcff9feu + 2u] = 0x30u;
    bus.bytes[0xcff9feu + 3u] = 0x20u;
    Write16(&bus, 0x800000u + (WRAM_FIELD_MAP_ID & 0xffffu), 2u);
    bus.bytes[0x800000u + (WRAM_FIELD_MAP_FLAGS & 0xffffu)] = 0u;
    bus.load_calls = 0u;
    bus.resources[0] = bus.resources[1] = 0u;
    bus.destinations[0] = bus.destinations[1] = 0u;
    Write16(&bus, 0x7ec000u, 0u);
    InitCpu(&cpu);
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    result = LoadAuxiliaryGraphics(&memory, &cpu, ReturnResource, &bus);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80f2b6u ||
        bus.load_calls != 2u || bus.resources[0] != 0x0162u ||
        bus.resources[1] != 0x0166u || bus.destinations[0] != 0xc000u ||
        bus.destinations[1] != 0x4000u ||
        Read16(&bus, WRAM_FIELD_AUXILIARY_RESOURCE_OFFSET) != 0xd234u ||
        Read16(&bus, WRAM_FIELD_AUXILIARY_TABLE_OFFSET) != 0xc002u ||
        Read16(&bus, WRAM_FIELD_PALETTE_SKIP_BYTES) != 0x0020u ||
        Read16(&bus, 0x800000u | SNES_VMADDL) != 0x1000u ||
        Read16(&bus, 0x800000u | SNES_DASL(0)) != 0x2000u || cpu.stack != 0x1ff0u) {
        fprintf(stderr, "FAIL normal auxiliary route: flow=%u pc=%06x calls=%u "
                "resource=%04x/%04x dest=%04x/%04x offset=%04x table=%04x "
                "skip=%04x vram=%04x dma=%04x stack=%04x\n", result.flow,
                result.pc, bus.load_calls, bus.resources[0], bus.resources[1],
                bus.destinations[0], bus.destinations[1],
                Read16(&bus, WRAM_FIELD_AUXILIARY_RESOURCE_OFFSET),
                Read16(&bus, WRAM_FIELD_AUXILIARY_TABLE_OFFSET),
                Read16(&bus, WRAM_FIELD_PALETTE_SKIP_BYTES),
                Read16(&bus, 0x800000u | SNES_VMADDL),
                Read16(&bus, 0x800000u | SNES_DASL(0)), cpu.stack);
        free(bus.bytes);
        return 1;
    }

    bus.bytes[0xcff90eu + 2u] = 0u;
    bus.load_calls = 0u;
    Write16(&bus, WRAM_FIELD_AUXILIARY_TABLE_OFFSET, 0x1234u);
    Write16(&bus, WRAM_FIELD_PALETTE_SKIP_BYTES, 0x5678u);
    bus.bytes[0x28u] = 0xaau;
    bus.bytes[0x29u] = 0xbbu;
    InitCpu(&cpu);
    cpu.data_bank = 0x80u;
    result = LoadAuxiliaryGraphics(&memory, &cpu, ReturnResource, &bus);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80f2b6u ||
        bus.load_calls != 0u ||
        Read16(&bus, WRAM_FIELD_AUXILIARY_TABLE_OFFSET) != 0xffffu ||
        Read16(&bus, WRAM_FIELD_PALETTE_SKIP_BYTES) != 0x0030u ||
        bus.bytes[0x28u] != 0u || bus.bytes[0x29u] != 0u) {
        fprintf(stderr, "FAIL normal empty auxiliary route: flow=%u pc=%06x "
                "calls=%u table=%04x skip=%04x aux=%02x%02x\n", result.flow,
                result.pc, bus.load_calls,
                Read16(&bus, WRAM_FIELD_AUXILIARY_TABLE_OFFSET),
                Read16(&bus, WRAM_FIELD_PALETTE_SKIP_BYTES),
                bus.bytes[0x29u], bus.bytes[0x28u]);
        free(bus.bytes);
        return 1;
    }

    free(bus.bytes);
    puts("scene graphics selector checks: 7 passed (normal/cave selectors; normal auxiliary load/empty; cave reset)");
    return 0;
}
