#include "core/cpu_internal.h"
#include "lufia2/system.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    RESOURCE_OFFSET = 0x8609ebu,
    RESOURCE_INDEX = 0x86ce36u,
    RESOURCE_POINTER = 0xcffcbcu,
    RESOURCE_BANK = 0x7eu,
    RESOURCE_BASE = 0x2000u,
    REGION_LIST = 0x2010u,
    REGION_SIZE = 9u,
    TARGET_STATE = 0x8609e0u,
    TARGET_PENDING = 0x8609e1u,
    REGION_SAVED_STACK = 0x8609e8u,
    CURRENT_REGION = 0x0009edu,
    MOVE_PHASE = 0x8611e3u,
    ACTIVE_OBJECT = 0x8611e7u,
    TILE_X = 0x8611f2u,
    TILE_Y = 0x8611f4u,
    PLAYER_OBJECT_ID = 2u,
    PLAYER_OBJECT = 0x1469u + PLAYER_OBJECT_ID * 0x1du,
    OBJECT_POSE = 0x0fu,
    FIELD_MAP_ID = 0x0005acu,
    FIELD_DESTINATION_X = 0x8605b0u,
    FIELD_DESTINATION_PARAMETERS = 0x8605b2u,
    LAST_REGION_TILE = 0x8609e6u
};
typedef struct Bus {
    uint8_t *bytes;
    unsigned frame_reads;
    uint8_t multiplier_a;
    uint8_t multiplier_b;
    uint16_t product;
} Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    unsigned transition_calls;
    uint8_t bad;
    uint8_t saw_disable;
    uint8_t force_bad_width;
} ChildState;
static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if (address == 0x0040u && (bus->frame_reads++ & 1u))
        ++bus->bytes[address];
    if ((uint16_t)address == 0x4216u) return (uint8_t)bus->product;
    if ((uint16_t)address == 0x4217u) return (uint8_t)(bus->product >> 8);
    return bus->bytes[address];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if ((uint16_t)address == 0x4202u) bus->multiplier_a = value;
    else if ((uint16_t)address == 0x4203u) {
        bus->multiplier_b = value;
        bus->product = (uint16_t)(bus->multiplier_a * bus->multiplier_b);
    }
    bus->bytes[address] = value;
}
static void Set16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}
static uint16_t Get16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] |
        (uint16_t)((uint16_t)bus->bytes[address + 1u] << 8));
}
static void SetRecord(Bus *bus, uint16_t base, uint8_t id, uint8_t min_x,
                      uint8_t min_y, uint8_t max_x, uint8_t max_y,
                      uint8_t parameters, uint16_t destination, uint8_t map_id) {
    const uint32_t address = ((uint32_t)RESOURCE_BANK << 16) | base;
    bus->bytes[address] = id;
    bus->bytes[address + 1u] = min_x;
    bus->bytes[address + 2u] = min_y;
    bus->bytes[address + 3u] = max_x;
    bus->bytes[address + 4u] = max_y;
    bus->bytes[address + 5u] = parameters;
    Set16(bus, address + 6u, destination);
    bus->bytes[address + 8u] = map_id;
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    Lufia2ExecutionResult nested = {LUFIA2_EXECUTION_RETURNED, 0u, 0u};
    if (frame_size != 2u) child->bad = 1u;
    if (site == 0x869e65u && target == 0x869eddu) {
        if (target != 0x869eddu || site != 0x869e65u) child->bad = 1u;
        const Lufia2ExecutionResult found = Lufia2WorldMapRegionSearch(
            child->memory, cpu);
        if (found.flow != LUFIA2_EXECUTION_RETURNED) child->bad = 1u;
    } else if (site == 0x869e81u && target == 0x86e709u) {
        if (target != 0x86e709u || site != 0x869e81u) child->bad = 1u;
        nested = Lufia2WorldMapIndexObjectRecord(child->memory, cpu);
        if (nested.flow != LUFIA2_EXECUTION_RETURNED || cpu->x != PLAYER_OBJECT)
            child->bad = 1u;
    } else if (site == 0x869ec9u && target == 0x86d37du) {
        if (child->transition_calls != 0u) child->bad = 1u;
        ++child->transition_calls;
        nested = Lufia2WorldMapStartFadeOut(child->memory, cpu);
    } else if (site == 0x869eccu && target == 0x86d397u) {
        if (child->transition_calls != 1u) child->bad = 1u;
        ++child->transition_calls;
        nested = Lufia2WorldMapWaitFade(child->memory, cpu, Child, child);
    } else if (site == 0x869ecfu && target == 0x86d32du) {
        if (child->transition_calls != 2u) child->bad = 1u;
        ++child->transition_calls;
        nested = Lufia2WorldMapResetDisplayState(
            child->memory, cpu, Child, child);
    } else if (site == 0x86d39cu && target == 0x86973eu) {
        nested = Lufia2WorldMapDisableDisplay(child->memory, cpu);
        if (Read(child->memory->context, 0x72u) == 0x80u &&
            Read(child->memory->context, 0x8611d9u) == 0xffu)
            child->saw_disable = 1u;
    } else if ((site == 0x86d39fu && target == 0x86974fu) ||
               (site == 0x86d32du && target == 0x86a2c6u)) {
        if (site == 0x86d32du) {
            nested = Lufia2WorldMapReadSecondObjectTarget(child->memory, cpu);
        } else {
            Write(child->memory->context, 0x860581u, 0u);
            nested = Lufia2WorldWaitForNextFrame(child->memory, cpu);
        }
    } else if (site == 0x86d33du && target == 0x86d3a5u) {
        nested = Lufia2WorldMapBlankDisplay(child->memory, cpu);
    } else {
        child->bad = 1u;
    }
    if (nested.flow != LUFIA2_EXECUTION_RETURNED) child->bad = 1u;
    ++child->calls;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = child->force_bad_width && site == 0x869e65u;
    cpu->decimal = 0u;
    SimulateRtsFrame(child->memory, cpu);
    return 1u;
}
static int RunPoseCase(Bus *bus, const Lufia2Memory *memory, uint8_t pose,
                       uint8_t force_bad_width) {
    static const uint8_t class_by_pose[] = {0x40u, 0x20u, 0x00u, 0x60u};
    memset(bus->bytes, 0, BUS_SIZE);
    bus->frame_reads = 0u;
    bus->multiplier_a = 0u;
    bus->multiplier_b = 0u;
    bus->product = 0u;
    Set16(bus, RESOURCE_OFFSET, 0u);
    Set16(bus, RESOURCE_INDEX, 0u);
    bus->bytes[RESOURCE_POINTER] = (uint8_t)RESOURCE_BASE;
    bus->bytes[RESOURCE_POINTER + 1u] = (uint8_t)(RESOURCE_BASE >> 8);
    bus->bytes[RESOURCE_POINTER + 2u] = RESOURCE_BANK;
    Set16(bus, ((uint32_t)RESOURCE_BANK << 16) | (RESOURCE_BASE + 6u),
          REGION_LIST - RESOURCE_BASE);
    SetRecord(bus, REGION_LIST, 2u, 10u, 20u, 12u, 25u,
              0xf3u, 0x1234u, 0x56u);
    SetRecord(bus, REGION_LIST + REGION_SIZE, 0x80u, 0u, 0u, 0u, 0u,
              0u, 0u, 0u);
    bus->bytes[TARGET_STATE] = 0u;
    bus->bytes[TARGET_PENDING] = 0u;
    bus->bytes[CURRENT_REGION] = 1u;
    bus->bytes[MOVE_PHASE] = 0x77u;
    bus->bytes[ACTIVE_OBJECT] = PLAYER_OBJECT_ID;
    Set16(bus, TILE_X, 11u);
    Set16(bus, TILE_Y, 21u);
    bus->bytes[PLAYER_OBJECT + OBJECT_POSE] = pose;
    /* Bytes match the four-byte table at $86:9ED9 in recomp/program/usa.asm. */
    for (unsigned i = 0u; i < sizeof(class_by_pose); ++i)
        bus->bytes[0x869ed9u + i] = class_by_pose[i];
    Set16(bus, REGION_SAVED_STACK, 0x1ff0u);
    bus->bytes[0x1ff1u] = 0x86u;
    bus->bytes[0x1ff2u] = 0x20u;
    ChildState child = {memory, 0u, 0u, 0u, 0u, force_bad_width};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapApplyRegionRecord(
        memory, &cpu, Child, &child);
    const uint8_t expected_parameters = (uint8_t)(class_by_pose[pose] | 3u);
    if (force_bad_width) {
        const int handed_off = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
            result.pc == 0x869e68u && cpu.resume_pc == 0x869e68u &&
            child.calls == 1u && !child.bad && cpu.index_is_8_bit;
        if (!handed_off) fprintf(stderr,
            "region apply width handoff: flow=%u pc=$%06X resume=$%06X calls=%u bad=%u X8=%u\n",
            (unsigned)result.flow, (unsigned)result.pc, cpu.resume_pc,
            child.calls, child.bad, cpu.index_is_8_bit);
        return handed_off;
    }
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869ed8u && child.calls == 9u &&
        child.transition_calls == 3u && !child.bad && child.saw_disable &&
        bus->bytes[FIELD_MAP_ID] == 0x56u &&
        Get16(bus, FIELD_DESTINATION_X) == 0x1234u &&
        bus->bytes[FIELD_DESTINATION_PARAMETERS] == expected_parameters &&
        bus->bytes[LAST_REGION_TILE] == 11u &&
        bus->bytes[LAST_REGION_TILE + 1u] == 21u &&
        bus->bytes[MOVE_PHASE] == 0u && bus->bytes[CURRENT_REGION] == 1u &&
        bus->bytes[0x860581u] == 0u && bus->bytes[0x8611d9u] == 0xffu &&
        bus->bytes[0x40u] == 1u &&
        bus->bytes[0x10u] == RESOURCE_BANK && cpu.data_bank == 0x86u &&
        cpu.stack == 0x1ff2u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal;
    if (!ok) fprintf(stderr,
        "region apply pose %u: flow=%u pc=$%06X calls=%u bad=%u map=$%02X dest=$%04X param=$%02X expected=$%02X stack=$%04X\n",
        pose, (unsigned)result.flow, (unsigned)result.pc, child.calls,
        child.bad, bus->bytes[FIELD_MAP_ID], Get16(bus, FIELD_DESTINATION_X),
        bus->bytes[FIELD_DESTINATION_PARAMETERS], expected_parameters, cpu.stack);
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u, 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (uint8_t pose = 0u; pose < 4u; ++pose)
        checks += (unsigned)RunPoseCase(&bus, &memory, pose, 0u);
    checks += (unsigned)RunPoseCase(&bus, &memory, 0u, 1u);
    free(bus.bytes);
    if (checks != 5u) {
        fprintf(stderr, "world-map region apply checks: %u/5 passed\n", checks);
        return 1;
    }
    puts("world-map region apply checks: 5 passed (4 pose classes, bad-width handoff)");
    return 0;
}
