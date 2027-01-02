#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    SPECIAL_LOCK = 0x8609e0u,
    SPECIAL_ENCOUNTERS = 0x8609e1u,
    ENCOUNTER_DISABLED = 0x8609eau,
    WORLD_MAP_MODE = 0x8611deu,
    ENCOUNTER_LOCK = 0x86123fu,
    STEP_COUNT = 0x8611e3u,
    PREVIOUS_STEP_COUNT = 0x8611e4u
};
typedef struct Bus {
    uint8_t *bytes;
    unsigned special_lock_reads;
} Bus;
typedef struct ChildState { unsigned calls; } ChildState;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if (address == SPECIAL_LOCK) ++bus->special_lock_reads;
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
    ++((ChildState *)context)->calls;
    return 0u;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (unsigned step = 0u; step <= 0xffu; ++step) {
        bus.bytes[SPECIAL_LOCK] = 1u;
        bus.bytes[SPECIAL_ENCOUNTERS] = 1u;
        bus.bytes[ENCOUNTER_DISABLED] = 0u;
        bus.bytes[WORLD_MAP_MODE] = 0u;
        bus.bytes[ENCOUNTER_LOCK] = 0u;
        bus.bytes[STEP_COUNT] = (uint8_t)step;
        bus.bytes[PREVIOUS_STEP_COUNT] = 0xffu;
        bus.special_lock_reads = 0u;
        ChildState child = {0u};
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x86u;
        cpu.data_bank = 0x86u;
        cpu.direct_page = 0u;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        const Lufia2ExecutionResult result = Lufia2WorldMapCheckEncounter(
            &memory, &cpu, Child, &child);
        if (result.flow != LUFIA2_EXECUTION_RETURNED ||
            result.pc != 0x869ca5u || child.calls != 0u ||
            bus.special_lock_reads != 1u ||
            bus.bytes[PREVIOUS_STEP_COUNT] != (uint8_t)step ||
            cpu.stack != 0x1ff0u || cpu.data_bank != 0x86u ||
            cpu.direct_page != 0u || !cpu.accumulator_is_8_bit ||
            cpu.index_is_8_bit) {
            fprintf(stderr,
                "step=$%02X: flow=%u pc=$%06X children=%u lock_reads=%u previous=$%02X\n",
                step, (unsigned)result.flow, (unsigned)result.pc, child.calls,
                bus.special_lock_reads, bus.bytes[PREVIOUS_STEP_COUNT]);
            free(bus.bytes);
            return 1;
        }
        ++passed;
    }
    free(bus.bytes);
    printf("world-map encounter $FF wrap checks: %u passed (all step bytes, special lock)\n",
           passed);
    return 0;
}
