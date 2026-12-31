#include "field/event_script_internal.h"
#include "lufia2/field.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, SCRIPT_BANK = 0x90u, SCRIPT_START = 0x9000u };

typedef struct TestBus {
    uint8_t *bytes;
    unsigned reader_calls;
    unsigned scroll_calls;
    unsigned sprite_calls;
    uint16_t scroll_x;
    uint16_t scroll_y;
} TestBus;

static uint8_t read_byte(void *context, uint32_t address) {
    return ((TestBus *)context)->bytes[address & 0x00ffffffu];
}

static void write_byte(void *context, uint32_t address, uint8_t value) {
    ((TestBus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    TestBus *bus = context;
    if (target == 0x80e8b9u && frame_size == 2u) {
        (void)site;
        cpu->accumulator = bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | cpu->y];
        cpu->y = (uint16_t)(cpu->y + 1u);
        cpu->stack = (uint16_t)(cpu->stack + frame_size);
        ++bus->reader_calls;
        return 1u;
    }
    if (target == 0x838d42u && frame_size == 3u) {
        bus->scroll_x = (uint16_t)(bus->bytes[0x56u] |
                                   ((uint16_t)bus->bytes[0x57u] << 8u));
        bus->scroll_y = (uint16_t)(bus->bytes[0x58u] |
                                   ((uint16_t)bus->bytes[0x59u] << 8u));
        ++bus->scroll_calls;
        cpu->stack = (uint16_t)(cpu->stack + frame_size);
        return 1u;
    }
    if (target == 0x83a21au && frame_size == 3u) {
        ++bus->sprite_calls;
        cpu->stack = (uint16_t)(cpu->stack + frame_size);
        cpu->index_is_8_bit = 1u;
        return 1u;
    }
    fprintf(stderr, "unexpected child target=$%06X site=$%06X frame=%u\n",
            target, site, frame_size);
    return 0u;
}

static int run_case(TestBus *bus, uint8_t actor_x, uint8_t actor_y,
                    uint8_t offset_x, uint8_t offset_y,
                    uint8_t expected_x, uint8_t expected_y) {
    memset(bus->bytes + ((uint32_t)SCRIPT_BANK << 16u), 0, 0x10000u);
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | SCRIPT_START] = offset_x;
    bus->bytes[((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + 1u)] = offset_y;
    bus->bytes[0x7e0000u | WRAM_ACTOR_TILE_X] = actor_x;
    bus->bytes[0x7e0000u | WRAM_ACTOR_TILE_Y] = actor_y;
    bus->reader_calls = bus->scroll_calls = bus->sprite_calls = 0u;
    bus->scroll_x = bus->scroll_y = 0xffffu;

    Lufia2Memory memory = {read_byte, write_byte, bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.y = SCRIPT_START;
    cpu.accumulator_is_8_bit = 1u;

    const Lufia2ExecutionResult result = Lufia2FieldCenterEventLayers(
        &memory, &cpu, child, bus);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x80cc35u && bus->reader_calls == 2u &&
        bus->scroll_calls == 1u && bus->sprite_calls == 1u &&
        bus->scroll_x == expected_x && bus->scroll_y == expected_y &&
        cpu.y == SCRIPT_START + 2u && cpu.stack == 0x1ff0u &&
        cpu.data_bank == 0x7eu;
    if (!ok) {
        fprintf(stderr,
                "center offsets $%02X/$%02X from $%02X/$%02X -> $%04X/$%04X expected $%02X/$%02X; flow=%u pc=$%06X Y=$%04X S=$%04X\n",
                offset_x, offset_y, actor_x, actor_y, bus->scroll_x,
                bus->scroll_y, expected_x, expected_y, (unsigned)result.flow,
                result.pc, cpu.y, cpu.stack);
    }
    return ok;
}

int main(void) {
    TestBus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes)
        return 2;
    unsigned checks = 0u;
    checks += (unsigned)run_case(&bus, 0u, 0u, 0xffu, 0xffu, 0xffu, 0xffu);
    checks += (unsigned)run_case(&bus, 0xffu, 0xfeu, 0x01u, 0x02u, 0u, 0u);
    checks += (unsigned)run_case(&bus, 5u, 7u, 0xffu, 0xfeu, 4u, 5u);
    free(bus.bytes);
    printf("center-layers byte-wrap checks: %u passed\n", checks);
    return checks == 3u ? 0 : 1;
}
