#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    BUFFER = 0x7e3800u,
    EVENT_FLAGS = 0x7e077eu,
    ACTOR_STATE = 0x7e05d2u,
    OBJECT_BITS = 0x7fd095u,
    SCENE_BYTES = 0x7e09dfu,
    SCRIPT_FLAGS = 0x7fd100u,
    MAP_ID = 0x7e05acu,
    LAYER_OFFSET = 0x7e05aau,
    BACKGROUND = 0x7ff8a0u,
    SAVE_MAP = BUFFER + 0x10u,
    SAVE_LAYER = BUFFER + 0x11u,
    SAVE_FLAGS = BUFFER + 0x12u,
    SAVE_ACTORS = BUFFER + 0x23eu,
    SAVE_OBJECT_BITS = BUFFER + 0x3a2u,
    SAVE_SCENE_BYTES = BUFFER + 0x3aau,
    SAVE_SCRIPT_FLAGS = BUFFER + 0x3b3u,
    SAVE_FIRST_STATE = BUFFER + 0x3b7u,
    SAVE_SECOND_STATE = BUFFER + 0x3b8u,
    SAVE_THIRD_STATE = BUFFER + 0x3b9u,
    SAVE_BACKGROUND = BUFFER + 0x3bau,
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

static unsigned checks;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int Check(int condition, const char *label, unsigned index,
                 unsigned got, unsigned expected) {
    ++checks;
    if (condition) return 0;
    fprintf(stderr, "FAIL %s index=%u got=%02x expected=%02x\n",
            label, index, got, expected);
    return 1;
}

static uint8_t Pattern(uint8_t seed, unsigned index) {
    return (uint8_t)(seed + index * 29u);
}

static void Fill(Bus *bus, uint32_t address, unsigned length, uint8_t seed) {
    for (unsigned i = 0u; i < length; ++i)
        bus->bytes[(address + i) & 0x00ffffffu] = Pattern(seed, i);
}

static int CheckRange(Bus *bus, uint32_t address, unsigned length,
                      uint8_t seed, const char *label) {
    int failures = 0;
    for (unsigned i = 0u; i < length; ++i)
        failures |= Check(Read(bus, address + i) == Pattern(seed, i), label,
                          i, Read(bus, address + i), Pattern(seed, i));
    return failures;
}

static int CheckCpu(const Lufia2CpuState *cpu, uint16_t a, uint16_t x,
                    uint16_t y, uint16_t stack, uint8_t db, const char *label) {
    int failures = 0;
    failures |= Check((cpu->accumulator & 0x00ffu) == (a & 0x00ffu), label, 0u,
                      cpu->accumulator & 0x00ffu, a & 0x00ffu);
    failures |= Check(cpu->x == x, label, 1u, cpu->x, x);
    failures |= Check(cpu->y == y, label, 2u, cpu->y, y);
    failures |= Check(cpu->stack == stack, label, 3u, cpu->stack, stack);
    failures |= Check(cpu->data_bank == db, label, 4u, cpu->data_bank, db);
    failures |= Check(cpu->accumulator_is_8_bit == 1u, label, 5u,
                      cpu->accumulator_is_8_bit, 1u);
    failures |= Check(cpu->index_is_8_bit == 0u, label, 6u,
                      cpu->index_is_8_bit, 0u);
    return failures;
}

static int CheckEventFlagRoundtrips(Bus *bus, const Lufia2Memory *memory,
                                    Lufia2CpuState *cpu) {
    int failures = 0;
    for (unsigned selected = 0u; selected < 256u; ++selected) {
        memset(&bus->bytes[EVENT_FLAGS], 0, 0x22cu);
        bus->bytes[EVENT_FLAGS + (selected >> 3u)] =
            (uint8_t)(1u << (selected & 7u));
        Lufia2ExecutionResult result = Lufia2CaptureFieldSaveState(memory, cpu);
        failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                          result.pc == 0x8eba80u,
                          "single event flag capture returns", selected,
                          (unsigned)result.flow, LUFIA2_EXECUTION_RETURNED);
        memset(&bus->bytes[EVENT_FLAGS], 0, 0x20u);
        result = Lufia2RestoreSavedFieldState(memory, cpu);
        failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                          result.pc == 0x8eba0cu,
                          "single event flag restore returns", selected,
                          (unsigned)result.flow, LUFIA2_EXECUTION_RETURNED);
        for (unsigned candidate = 0u; candidate < 256u; ++candidate) {
            const uint8_t mask = (uint8_t)(1u << (candidate & 7u));
            const uint8_t actual = bus->bytes[EVENT_FLAGS + (candidate >> 3u)] & mask;
            const uint8_t expected = candidate == selected ? mask : 0u;
            failures |= Check(actual == expected,
                              "one selected flag survives save/restore",
                              candidate, actual, expected);
        }
    }
    return failures;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    memset(&cpu, 0, sizeof(cpu));
    cpu.accumulator = 0x6a35u;
    cpu.x = 0x4567u;
    cpu.y = 0x89abu;
    cpu.data_bank = 0x7eu;
    cpu.program_bank = 0x8eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;

    const uint16_t original_a = cpu.accumulator;
    const uint16_t original_x = cpu.x;
    const uint16_t original_y = cpu.y;
    const uint16_t original_stack = cpu.stack;
    const uint8_t original_db = cpu.data_bank;
    Fill(&bus, EVENT_FLAGS, 0x22cu, 0x11u);
    Fill(&bus, ACTOR_STATE, 0x164u, 0x31u);
    Fill(&bus, OBJECT_BITS, 9u, 0x51u);
    Fill(&bus, SCENE_BYTES, 9u, 0x71u);
    Fill(&bus, SCRIPT_FLAGS, 4u, 0x91u);
    bus.bytes[MAP_ID] = 0xa2u;
    bus.bytes[LAYER_OFFSET] = 0xb3u;
    bus.bytes[BACKGROUND] = 0xc4u;
    bus.bytes[0x7e05bdu] = 0xd5u;
    bus.bytes[0x7e05beu] = 0xe6u;
    bus.bytes[0x7e05bfu] = 0xf7u;
    memset(&bus.bytes[BUFFER], 0xee, 0x400u);

    int failures = 0;
    Lufia2ExecutionResult result = Lufia2CaptureFieldSaveState(&memory, &cpu);
    failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                      result.pc == 0x8eba80u,
                      "capture returns at source boundary", 0u,
                      (unsigned)result.flow, LUFIA2_EXECUTION_RETURNED);
    failures |= CheckRange(&bus, SAVE_FLAGS, 0x22cu, 0x11u,
                           "captured field/event block");
    failures |= CheckRange(&bus, SAVE_ACTORS, 0x164u, 0x31u,
                           "captured actor runtime block");
    for (unsigned i = 0u; i < 8u; ++i)
        failures |= Check(Read(&bus, SAVE_OBJECT_BITS + i) == Pattern(0x51u, i),
                          "captured object-state bytes", i,
                          Read(&bus, SAVE_OBJECT_BITS + i), Pattern(0x51u, i));
    failures |= Check(Read(&bus, SAVE_OBJECT_BITS + 8u) == Pattern(0x71u, 0u),
                      "scene-byte copy overwrites overlapping object tail", 8u,
                      Read(&bus, SAVE_OBJECT_BITS + 8u), Pattern(0x71u, 0u));
    failures |= CheckRange(&bus, SAVE_SCENE_BYTES, 9u, 0x71u,
                           "captured scene bytes");
    failures |= CheckRange(&bus, SAVE_SCRIPT_FLAGS, 4u, 0x91u,
                           "captured script flags");
    failures |= Check(Read(&bus, SAVE_MAP) == 0xa2u, "captured map byte", 0u,
                      Read(&bus, SAVE_MAP), 0xa2u);
    failures |= Check(Read(&bus, SAVE_LAYER) == 0xb3u, "captured layer byte", 0u,
                      Read(&bus, SAVE_LAYER), 0xb3u);
    failures |= Check(Read(&bus, SAVE_FIRST_STATE) == 0xd5u &&
                      Read(&bus, SAVE_SECOND_STATE) == 0xe6u &&
                      Read(&bus, SAVE_THIRD_STATE) == 0xf7u,
                      "captured three state bytes", 0u,
                      Read(&bus, SAVE_FIRST_STATE), 0xd5u);
    failures |= Check(Read(&bus, SAVE_BACKGROUND) == 0xc4u,
                      "captured background byte", 0u,
                      Read(&bus, SAVE_BACKGROUND), 0xc4u);
    failures |= CheckCpu(&cpu, original_a, original_x, original_y, original_stack,
                         original_db, "capture preserves CPU state");

    memset(&bus.bytes[EVENT_FLAGS], 0xaau, 0x22cu);
    memset(&bus.bytes[ACTOR_STATE], 0xaau, 0x164u);
    memset(&bus.bytes[OBJECT_BITS], 0xaau, 9u);
    memset(&bus.bytes[SCENE_BYTES], 0xaau, 9u);
    memset(&bus.bytes[SCRIPT_FLAGS], 0xaau, 4u);
    bus.bytes[MAP_ID] = bus.bytes[LAYER_OFFSET] = bus.bytes[BACKGROUND] = 0xaau;
    bus.bytes[0x7e05bdu] = bus.bytes[0x7e05beu] = bus.bytes[0x7e05bfu] = 0xaau;

    result = Lufia2RestoreSavedFieldState(&memory, &cpu);
    failures |= Check(result.flow == LUFIA2_EXECUTION_RETURNED &&
                      result.pc == 0x8eba0cu,
                      "restore returns at source boundary", 0u,
                      (unsigned)result.flow, LUFIA2_EXECUTION_RETURNED);
    failures |= CheckRange(&bus, EVENT_FLAGS, 0x22cu, 0x11u,
                           "restored field/event block");
    failures |= CheckRange(&bus, ACTOR_STATE, 0x164u, 0x31u,
                           "restored actor runtime block");
    for (unsigned i = 0u; i < 8u; ++i)
        failures |= Check(Read(&bus, OBJECT_BITS + i) == Pattern(0x51u, i),
                          "restored object-state bytes", i,
                          Read(&bus, OBJECT_BITS + i), Pattern(0x51u, i));
    failures |= Check(Read(&bus, OBJECT_BITS + 8u) == Pattern(0x71u, 0u),
                      "restored object tail uses overlapped scene byte", 8u,
                      Read(&bus, OBJECT_BITS + 8u), Pattern(0x71u, 0u));
    failures |= CheckRange(&bus, SCENE_BYTES, 9u, 0x71u,
                           "restored scene bytes");
    failures |= CheckRange(&bus, SCRIPT_FLAGS, 4u, 0x91u,
                           "restored script flags");
    failures |= Check(Read(&bus, MAP_ID) == 0xa2u, "restored map byte", 0u,
                      Read(&bus, MAP_ID), 0xa2u);
    failures |= Check(Read(&bus, LAYER_OFFSET) == 0xb3u,
                      "restored layer byte", 0u, Read(&bus, LAYER_OFFSET), 0xb3u);
    failures |= Check(Read(&bus, 0x7e05bdu) == 0xd5u &&
                      Read(&bus, 0x7e05beu) == 0xe6u &&
                      Read(&bus, 0x7e05bfu) == 0xf7u,
                      "restored three state bytes", 0u, Read(&bus, 0x7e05bdu), 0xd5u);
    failures |= Check(Read(&bus, BACKGROUND) == 0xc4u,
                      "restored background byte", 0u, Read(&bus, BACKGROUND), 0xc4u);
    failures |= CheckCpu(&cpu, original_a, original_x, original_y, original_stack,
                         original_db, "restore preserves CPU state");

    failures |= CheckEventFlagRoundtrips(&bus, &memory, &cpu);

    if (failures) {
        fprintf(stderr, "field save transfer: %u checks, failures present\n", checks);
        free(bus.bytes);
        return 1;
    }
    printf("field save state transfer test: %u checks passed (five spans, scalar fields, overlap and CPU restoration)\n",
           checks);
    free(bus.bytes);
    return 0;
}
