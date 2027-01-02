#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/field/field_scene_graphics.c"

enum {
    BUS_SIZE = 1 << 24,
    SCENE_INDEX_TABLE = 0xcffba6u,
    SCENE_POINTER_TABLE = 0xcffc98u,
    SCENE_LIST_BANK = 0xa1u,
    SCENE_LIST_BASE = 0x9000u,
    SCENE_LIST = (SCENE_LIST_BANK << 16) | SCENE_LIST_BASE,
    HEADER_RELATIVE = 0x0100u,
    HEADER_X = 0x34u,
    HEADER_Y = 0x12u,
    MAP_ID = 0x7e0000u + WRAM_FIELD_MAP_ID,
    MAP_FLAGS = 0x7e0000u + WRAM_FIELD_MAP_FLAGS,
    SCENE_COUNT = WRAM_FIELD_SCENE_RECORD_COUNT,
    SCENE_OFFSETS = WRAM_FIELD_SCENE_RECORD_OFFSETS,
    SCENE_HEADERS = WRAM_FIELD_SCENE_RECORD_HEADER_WORDS,
};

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

static void Seed(Bus *bus, uint8_t count) {
    bus->bytes[MAP_ID] = 1u;
    bus->bytes[MAP_ID + 1u] = 0u;
    bus->bytes[MAP_FLAGS] = 0u;
    bus->bytes[SCENE_INDEX_TABLE + 1u] = 1u;
    Write16(bus, SCENE_POINTER_TABLE, SCENE_LIST_BASE);
    bus->bytes[SCENE_LIST + 2u] = count;
    for (unsigned i = 0; i < 256u; ++i)
        Write16(bus, SCENE_LIST + 3u + 2u * i, HEADER_RELATIVE);
    bus->bytes[SCENE_LIST + HEADER_RELATIVE] = HEADER_X;
    bus->bytes[SCENE_LIST + HEADER_RELATIVE + 1u] = HEADER_Y;
}

static Lufia2ExecutionResult Run(Bus *bus, Lufia2CpuState *cpu) {
    const Lufia2Memory memory = {Read, Write, bus, NULL, NULL};
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x80u;
    cpu->data_bank = 0x7eu;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    return IndexSceneRecords(&memory, cpu);
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;

    Seed(&bus, 1u);
    Lufia2CpuState cpu;
    Lufia2ExecutionResult result = Run(&bus, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80f028u ||
        Read16(&bus, SCENE_OFFSETS) != 0x9101u ||
        bus.bytes[SCENE_HEADERS] != HEADER_X ||
        bus.bytes[SCENE_HEADERS + 1u] != HEADER_Y ||
        Read16(&bus, SCENE_OFFSETS + 2u) != 0u ||
        bus.bytes[SCENE_COUNT] != 1u || cpu.data_bank != 0x7eu ||
        cpu.stack != 0x1ff0u) {
        fprintf(stderr, "FAIL scene record count 1: flow=%u pc=%06x offset=%04x "
                "header=%02x%02x sentinel=%04x count=%u DB=%02x S=%04x\n",
                result.flow, result.pc, Read16(&bus, SCENE_OFFSETS),
                bus.bytes[SCENE_HEADERS], bus.bytes[SCENE_HEADERS + 1u],
                Read16(&bus, SCENE_OFFSETS + 2u), bus.bytes[SCENE_COUNT],
                cpu.data_bank, cpu.stack);
        free(bus.bytes);
        return 1;
    }

    for (uint32_t i = 0; i < 0x500u; ++i)
        bus.bytes[(SCENE_OFFSETS + i) & 0x00ffffffu] = 0u;
    for (uint32_t i = 0; i < 0x500u; ++i)
        bus.bytes[(SCENE_HEADERS + i) & 0x00ffffffu] = 0u;
    Seed(&bus, 0u);
    result = Run(&bus, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80f028u ||
        Read16(&bus, SCENE_OFFSETS + 2u * 255u) != 0x9101u ||
        bus.bytes[SCENE_HEADERS + 2u * 255u] != HEADER_X ||
        bus.bytes[SCENE_HEADERS + 2u * 255u + 1u] != HEADER_Y ||
        Read16(&bus, SCENE_OFFSETS + 0x0200u) != 0u ||
        bus.bytes[SCENE_COUNT] != 0u || cpu.data_bank != 0x7eu ||
        cpu.stack != 0x1ff0u) {
        fprintf(stderr, "FAIL scene record count 0: flow=%u pc=%06x last=%04x "
                "header=%02x%02x post-array=%04x count=%u DB=%02x S=%04x\n",
                result.flow, result.pc, Read16(&bus, SCENE_OFFSETS + 2u * 255u),
                bus.bytes[SCENE_HEADERS + 2u * 255u],
                bus.bytes[SCENE_HEADERS + 2u * 255u + 1u],
                Read16(&bus, SCENE_OFFSETS + 0x0200u), bus.bytes[SCENE_COUNT],
                cpu.data_bank, cpu.stack);
        free(bus.bytes);
        return 1;
    }

    free(bus.bytes);
    puts("scene graphics index checks: 2 passed (one record and zero-count 8-bit wrap to 256; caller DB/stack restored)");
    return 0;
}
