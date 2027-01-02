#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ENCOUNTER_DISABLED = 0x8609eau,
    WORLD_MAP_MODE = 0x8611deu,
    ENCOUNTER_LOCK = 0x86123fu,
    STEP_COUNT = 0x8611e3u,
    PREVIOUS_STEP_COUNT = 0x8611e4u
};
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState { unsigned calls; } ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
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

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t disabled, uint8_t map_mode, uint8_t lock,
                   uint8_t step_count) {
    bus->bytes[ENCOUNTER_DISABLED] = disabled;
    bus->bytes[WORLD_MAP_MODE] = map_mode;
    bus->bytes[ENCOUNTER_LOCK] = lock;
    bus->bytes[STEP_COUNT] = step_count;
    bus->bytes[PREVIOUS_STEP_COUNT] = (uint8_t)(step_count ^ 0xffu);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.direct_page = 0u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    ChildState child = {0u};
    const Lufia2ExecutionResult result = Lufia2WorldMapCheckEncounter(
        memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869ca5u && child.calls == 0u &&
        bus->bytes[PREVIOUS_STEP_COUNT] == step_count &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x86u &&
        cpu.direct_page == 0u && cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok) {
        fprintf(stderr,
            "disabled=$%02X mode=$%02X lock=$%02X step=$%02X: flow=%u pc=$%06X children=%u prev=$%02X\n",
            disabled, map_mode, lock, step_count, (unsigned)result.flow,
            (unsigned)result.pc, child.calls, bus->bytes[PREVIOUS_STEP_COUNT]);
    }
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned passed = 0u;
    for (unsigned disabled = 0u; disabled <= 0xffu; ++disabled) {
        for (unsigned mode = 0u; mode <= 0xffu; ++mode) {
            const uint8_t lock = (disabled == 0u && mode == 0u) ? 1u : 0u;
            const uint8_t step = (uint8_t)(disabled + mode);
            if (!RunCase(&bus, &memory, (uint8_t)disabled, (uint8_t)mode,
                         lock, step)) {
                free(bus.bytes);
                fprintf(stderr, "world-map encounter gate checks: %u/65791 passed\n",
                        passed);
                return 1;
            }
            ++passed;
        }
    }
    for (unsigned lock = 1u; lock <= 0xffu; ++lock) {
        if (!RunCase(&bus, &memory, 0u, 0u, (uint8_t)lock,
                     (uint8_t)(lock ^ 0x5au))) {
            free(bus.bytes);
            fprintf(stderr, "world-map encounter gate checks: %u/65791 passed\n",
                    passed);
            return 1;
        }
        ++passed;
    }
    free(bus.bytes);
    printf("world-map encounter gate checks: %u passed (disabled/mode and lock domains)\n",
           passed);
    return 0;
}
