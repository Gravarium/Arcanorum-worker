#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    TILE_X = 0x8611f2u,
    TILE_Y = 0x8611f4u,
    TILE_LIST = 0x7fe000u,
    PREVIOUS_STEP = 0x8611e4u,
    STEP_COUNT = 0x8611e3u,
    SPECIAL_ENCOUNTERS = 0x8609e1u
};
typedef struct Bus {
    uint8_t *bytes;
    uint32_t last_tile_list_address;
    unsigned tile_list_reads;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if (address >= TILE_LIST && address < TILE_LIST + 0x10000u) {
        bus->last_tile_list_address = address;
        ++bus->tile_list_reads;
    }
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    (void)cpu;
    (void)target;
    (void)site;
    (void)frame_size;
    ++*(unsigned *)context;
    return 0u;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (unsigned tile_x = 0u; tile_x <= 0xffu; ++tile_x) {
        for (unsigned tile_y = 0u; tile_y <= 0xffu; ++tile_y) {
            bus.bytes[TILE_X] = (uint8_t)tile_x;
            bus.bytes[TILE_X + 1u] = 0u;
            bus.bytes[TILE_Y] = (uint8_t)tile_y;
            bus.bytes[TILE_Y + 1u] = 0u;
            bus.bytes[PREVIOUS_STEP] = 0xffu;
            bus.bytes[STEP_COUNT] = (uint8_t)(tile_x + tile_y);
            bus.bytes[SPECIAL_ENCOUNTERS] = 0u;
            bus.tile_list_reads = 0u;
            bus.last_tile_list_address = 0u;
            unsigned child_calls = 0u;
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x86u;
            cpu.data_bank = 0x86u;
            cpu.direct_page = 0u;
            cpu.stack = 0x1ff0u;
            cpu.accumulator_is_8_bit = 1u;
            cpu.index_is_8_bit = 0u;
            const Lufia2ExecutionResult result = Lufia2WorldMapCheckEncounter(
                &memory, &cpu, Child, &child_calls);
            const uint32_t selector = ((tile_y & 0xfcu) << 4) + (tile_x >> 2);
            const uint32_t expected_address = TILE_LIST + selector;
            if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                result.pc != 0x869d56u || child_calls != 0u ||
                bus.tile_list_reads != 1u ||
                bus.last_tile_list_address != expected_address ||
                cpu.stack != 0x1ff0u || cpu.data_bank != 0x86u ||
                cpu.direct_page != 0u || !cpu.accumulator_is_8_bit ||
                cpu.index_is_8_bit) {
                fprintf(stderr,
                    "tile x=$%02X y=$%02X: flow=%u pc=$%06X list=$%06X expected=$%06X reads=%u children=%u\n",
                    tile_x, tile_y, (unsigned)result.flow, (unsigned)result.pc,
                    bus.last_tile_list_address, expected_address,
                    bus.tile_list_reads, child_calls);
                free(bus.bytes);
                return 1;
            }
            ++passed;
        }
    }
    free(bus.bytes);
    printf("world-map empty region-weight checks: %u passed (coordinate selector and zero-weight exit)\n",
           passed);
    return 0;
}
