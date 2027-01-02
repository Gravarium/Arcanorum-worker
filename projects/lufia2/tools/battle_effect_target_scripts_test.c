#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, SCRIPT_SLOTS = 0x7e4f8fu, SCRIPT_STRIDE = 0x2cu,
       ACTIVE_COUNT = 0x7e1becu, TARGET_COUNT = 0x7e4f0au,
       FIRST_ENEMY = 0x7e4f0bu, STREAM = 0x00c3u };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static void Init(Lufia2Memory *memory, Bus *bus, Lufia2CpuState *cpu) {
    *memory = (Lufia2Memory){Read, Write, bus, NULL, NULL};
    *cpu = (Lufia2CpuState){0};
    cpu->program_bank = 0x81u; cpu->data_bank = 0x7eu; cpu->stack = 0x1ff0u;
    cpu->y = 0x4f8fu; cpu->accumulator_is_8_bit = 1u; cpu->index_is_8_bit = 0u;
    Write(bus, STREAM, 0x23u); Write(bus, STREAM + 1u, 0x81u); Write(bus, STREAM + 2u, 0x95u);
    Write(bus, 0x958123u, 0x21u); Write(bus, 0x958124u, 0x43u);
}

static int NoTargets(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory; Lufia2CpuState cpu;
    Init(&memory, &bus, &cpu);
    Write(&bus, TARGET_COUNT, 0u);
    Write(&bus, SCRIPT_SLOTS, 1u); Write(&bus, ACTIVE_COUNT, 1u);
    const Lufia2ExecutionResult result = Lufia2BattleEffectSpawnScriptsForTargets(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x81929du &&
        Read(&bus, STREAM) == 0x25u && Read(&bus, STREAM + 1u) == 0x81u &&
        Read(&bus, ACTIVE_COUNT) == 1u && cpu.y == 0x4f8fu && cpu.stack == 0x1ff0u;
    free(bus.bytes);
    return ok;
}

static int TwoTargets(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory; Lufia2CpuState cpu;
    Init(&memory, &bus, &cpu);
    Write(&bus, TARGET_COUNT, 2u);
    Write(&bus, SCRIPT_SLOTS, 1u); Write(&bus, ACTIVE_COUNT, 1u);
    Write16(&bus, SCRIPT_SLOTS + 0x13u, 0x1111u);
    Write16(&bus, SCRIPT_SLOTS + 0x15u, 0x2222u);
    Write16(&bus, SCRIPT_SLOTS + 0x17u, 0x3333u);
    Write16(&bus, SCRIPT_SLOTS + 0x19u, 0x4444u);
    Write(&bus, FIRST_ENEMY, 0x80u);
    Write(&bus, FIRST_ENEMY + 1u, 0xfeu);
    Write(&bus, FIRST_ENEMY + 2u, 0x35u);
    Write(&bus, FIRST_ENEMY + 10u, 5u);
    Write(&bus, FIRST_ENEMY + 11u, 0x12u);
    Write(&bus, FIRST_ENEMY + 12u, 0x34u);
    Write(&bus, FIRST_ENEMY + 13u, 0x56u);
    Write(&bus, FIRST_ENEMY + 21u, 3u);
    const Lufia2ExecutionResult result = Lufia2BattleEffectSpawnScriptsForTargets(&memory, &cpu);
    const uint32_t first = SCRIPT_SLOTS + SCRIPT_STRIDE;
    const uint32_t second = SCRIPT_SLOTS + 2u * SCRIPT_STRIDE;
    const int common = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x81929du &&
        Read(&bus, STREAM) == 0x25u && Read(&bus, STREAM + 1u) == 0x81u &&
        Read(&bus, ACTIVE_COUNT) == 3u && cpu.y == 0x4f8fu && cpu.stack == 0x1ff0u;
    const int first_ok = Read(&bus, first) == 1u && Read(&bus, first + 1u) == 1u &&
        Read16(&bus, first + 3u) == 0x4321u &&
        Read16(&bus, first + 0x13u) == 0x1111u && Read16(&bus, first + 0x15u) == 0x2222u &&
        Read16(&bus, first + 0x17u) == 0x3333u && Read16(&bus, first + 0x19u) == 0x4444u &&
        Read16(&bus, first + 0x1fu) == 0x80u && Read16(&bus, first + 0x21u) == 0xfeu &&
        Read16(&bus, first + 0x23u) == 0x35u && Read(&bus, first + 0x25u) == 4u;
    const int second_ok = Read(&bus, second) == 1u && Read(&bus, second + 1u) == 1u &&
        Read16(&bus, second + 3u) == 0x4321u &&
        Read16(&bus, second + 0x13u) == 0x1111u && Read16(&bus, second + 0x15u) == 0x2222u &&
        Read16(&bus, second + 0x17u) == 0x3333u && Read16(&bus, second + 0x19u) == 0x4444u &&
        Read16(&bus, second + 0x1fu) == 0x12u && Read16(&bus, second + 0x21u) == 0x34u &&
        Read16(&bus, second + 0x23u) == 0x56u && Read(&bus, second + 0x25u) == 2u;
    free(bus.bytes);
    return common && first_ok && second_ok;
}

static int FullPool(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory; Lufia2CpuState cpu;
    Init(&memory, &bus, &cpu);
    Write(&bus, TARGET_COUNT, 1u);
    for (unsigned slot = 0u; slot < 30u; ++slot)
        Write(&bus, SCRIPT_SLOTS + slot * SCRIPT_STRIDE, 1u);
    Write(&bus, ACTIVE_COUNT, 30u);
    const Lufia2ExecutionResult result = Lufia2BattleEffectSpawnScriptsForTargets(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == 0x818fc2u &&
        Read(&bus, STREAM) == 0x25u && Read(&bus, STREAM + 1u) == 0x81u &&
        Read(&bus, ACTIVE_COUNT) == 30u;
    if (!ok)
        fprintf(stderr, "full target-script pool result=%u/$%06X count=%u cursor=$%02X%02X\\n",
                result.flow, result.pc, Read(&bus, ACTIVE_COUNT), Read(&bus, STREAM + 1u), Read(&bus, STREAM));
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int zero = NoTargets();
    const int multiple = TwoTargets();
    const int full = FullPool();
    if (!zero || !multiple || !full) {
        fprintf(stderr, "target script spawn checks: zero-target=%d two-targets=%d full-pool=%d\n", zero, multiple, full);
        return 1;
    }
    puts("target script spawn checks: 3 passed (zero targets, two targets, full-pool boundary)");
    return 0;
}
