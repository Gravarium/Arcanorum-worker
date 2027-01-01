#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    BLOCK_PTR_DP = 0x08u,
    TILE_OFFSET_DP = 0x00u,
    TARGET_X_DP = 0x58u,
    TARGET_Y_DP = 0x5au,
    PRIMARY_PTR_DP = 0xdfu,
    SECONDARY_PTR_DP = 0xe3u,
    CLASS_PTR_DP = 0xedu,
    BLOCK_DATA = 0x7f1000u,
    PRIMARY_LIST = 0x7f2000u,
    SECONDARY_LIST = 0x7f3000u,
    CLASS_TABLE = 0x7f4000u
};

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    uint8_t bad_call;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Set16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static void Set24(Bus *bus, uint8_t dp, uint32_t value) {
    bus->bytes[dp] = (uint8_t)value;
    bus->bytes[(uint8_t)(dp + 1u)] = (uint8_t)(value >> 8);
    bus->bytes[(uint8_t)(dp + 2u)] = (uint8_t)(value >> 16);
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    if (target != 0x86ae05u || site != 0x869a78u || frame_size != 2u ||
        cpu->data_bank != 0x7fu) {
        child->bad_call = 1u;
        return 0u;
    }
    ++child->calls;
    cpu->accumulator_is_8_bit = 0u; /* child caller entered M=16 */
    cpu->index_is_8_bit = 0u;
    cpu->decimal = 0u;
    SimulateRtsFrame(child->memory, cpu);
    return 1u;
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint16_t block, uint8_t x, uint8_t y, uint8_t tile_id,
                   uint8_t class_byte) {
    Set16(bus, BLOCK_PTR_DP, 0x1000u);
    Set16(bus, BLOCK_DATA, block);
    bus->bytes[TARGET_X_DP] = x;
    bus->bytes[TARGET_Y_DP] = y;
    Set24(bus, PRIMARY_PTR_DP, PRIMARY_LIST);
    Set24(bus, SECONDARY_PTR_DP, SECONDARY_LIST);
    Set24(bus, CLASS_PTR_DP, CLASS_TABLE);
    const uint8_t quadrant = (uint8_t)(((y & 1u) << 2) | ((x & 1u) << 1));
    const uint16_t block_base = (uint16_t)(block << 3);
    const uint16_t list_index = (uint16_t)(block_base + quadrant);
    const uint32_t list_address = (block_base & 0x8000u) ? SECONDARY_LIST : PRIMARY_LIST;
    bus->bytes[list_address + list_index] = tile_id;
    bus->bytes[CLASS_TABLE + (uint32_t)tile_id * 5u + 1u] = class_byte;

    ChildState child = {memory, 0u, 0u};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapReadTileClass(
        memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869ab0u && child.calls == 1u && !child.bad_call &&
        cpu.data_bank == 0x86u && cpu.stack == 0x1ff0u &&
        (bus->bytes[TILE_OFFSET_DP] & 0xffu) == (class_byte & 0xf0u);
    if (!ok) {
        fprintf(stderr, "block=$%04X x=%u y=%u tile=$%02X class=$%02X: flow=%u pc=$%06X got=$%02X db=$%02X calls=%u bad=%u\n",
                block, x, y, tile_id, class_byte,
                (unsigned)result.flow, (unsigned)result.pc,
                bus->bytes[TILE_OFFSET_DP], cpu.data_bank,
                child.calls, child.bad_call);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned secondary = 0u; secondary < 2u; ++secondary) {
        const uint16_t block = secondary ? 0x1000u : 2u;
        for (unsigned y = 0u; y < 2u; ++y) {
            for (unsigned x = 0u; x < 2u; ++x) {
                const unsigned quadrant = (y << 2u) | (x << 1u);
                for (unsigned tile_id = 0u; tile_id < 256u; ++tile_id) {
                    const uint8_t class_byte = (uint8_t)(tile_id * 37u +
                        secondary * 71u + quadrant * 19u);
                    if (!RunCase(&bus, &memory, block, (uint8_t)x,
                                 (uint8_t)y, (uint8_t)tile_id, class_byte)) {
                        free(bus.bytes);
                        return 1;
                    }
                    ++checks;
                }
            }
        }
    }
    if (checks != 2048u) {
        fprintf(stderr, "world-map tile-class lookup checks: %u/2048 passed\n", checks);
        free(bus.bytes);
        return 1;
    }
    printf("world-map tile-class lookup checks: %u passed (all tile IDs, list signs, coordinate parities, and class bytes)\n",
           checks);
    free(bus.bytes);
    return 0;
}
