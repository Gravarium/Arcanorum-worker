#include "core/child_call.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ENEMY_POINTERS = 0x7e0a6eu,
    GROUP_IDS = 0x7e1300u,
    RECORD_BASE = 0x7e1000u,
    RECORD_STRIDE = 0x0100u,
    RECORD_GRAPHICS_ID = 0x50u
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

typedef struct Children {
    const Lufia2Memory *memory;
    unsigned calls;
    unsigned sprite_calls;
    unsigned size_calls;
    unsigned attribute_calls;
} Children;

static uint32_t CanonicalAddress(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (bank >= 0x80u && bank <= 0xbfu && offset < 0x2000u)
        return 0x7e0000u | offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    const Bus *bus = context;
    return bus->bytes[CanonicalAddress(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[CanonicalAddress(address)] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Children *children = context;
    const uint16_t x = cpu->x;
    const uint16_t y = cpu->y;
    (void)site;
    if (frame_size != 3u) return 0u;
    if (target == 0x81fbc6u) {
        ++children->sprite_calls;
        cpu->accumulator = 0x24u;
    } else if (target == 0x81fb8eu) {
        ++children->size_calls;
        cpu->accumulator = 0x0404u;
    } else if (target == 0x81fba2u) {
        ++children->attribute_calls;
        cpu->accumulator = 0x12u;
    } else {
        return 0u;
    }
    cpu->program_bank = 0x85u;
    cpu->data_bank = 0x85u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
    cpu->decimal = 0u;
    cpu->direct_page = 0u;
    cpu->x = x;
    cpu->y = y;
    SimulateRtlFrame(children->memory, cpu);
    ++children->calls;
    return 1u;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Children children = {&memory, 0u, 0u, 0u, 0u};
    Lufia2CpuState cpu = {0};
    const uint8_t keys[] = {0x21u, 0x22u, 0x23u, 0x24u};
    for (unsigned index = 0u; index < sizeof(keys); ++index) {
        const uint16_t pointer = (uint16_t)(0x1000u + index * RECORD_STRIDE);
        Write16(&bus, ENEMY_POINTERS + 2u * index, pointer);
        Write(&bus, 0x7e0000u | (pointer + RECORD_GRAPHICS_ID), keys[index]);
    }

    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2BattleBuildEnemyGraphicsGroups(
        &memory, &cpu, Child, &children);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x85df73u && cpu.resume_pc == 0x85df73u &&
        Read(&bus, GROUP_IDS) == keys[0] &&
        Read(&bus, GROUP_IDS + 1u) == keys[1] &&
        Read(&bus, GROUP_IDS + 2u) == keys[2] &&
        children.calls == 9u && children.sprite_calls == 3u &&
        children.size_calls == 3u && children.attribute_calls == 3u &&
        cpu.data_bank == 0x85u && cpu.stack == 0x1fefu;
    if (!ok) {
        fprintf(stderr, "enemy graphics group limit mismatch: flow=%u pc=$%06X resume=$%06X groups=$%02X/$%02X/$%02X calls=%u/%u/%u/%u DB=$%02X S=$%04X\n",
                result.flow, result.pc, cpu.resume_pc,
                Read(&bus, GROUP_IDS), Read(&bus, GROUP_IDS + 1u),
                Read(&bus, GROUP_IDS + 2u), children.calls,
                children.sprite_calls, children.size_calls,
                children.attribute_calls, cpu.data_bank, cpu.stack);
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    puts("enemy graphics group capacity: full three slots hand off on fourth distinct key");
    return 0;
}
