#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, EFFECT_POOL = 0x7e0000u, STREAM_POINTER = 0x00c3u };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static int RunRepeat(uint8_t start, uint8_t expected_count, uint16_t before,
                     uint16_t target, uint16_t expected_stream, int expected_zero) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    const uint16_t slot = 0x4f8fu;
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0x97u;
    cpu.stack = 0x1ff0u;
    cpu.y = slot;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Write(&bus, STREAM_POINTER, (uint8_t)before);
    Write(&bus, STREAM_POINTER + 1u, (uint8_t)(before >> 8));
    Write(&bus, EFFECT_POOL + slot + 7u, start);
    Write(&bus, EFFECT_POOL + slot + 8u, (uint8_t)target);
    Write(&bus, EFFECT_POOL + slot + 9u, (uint8_t)(target >> 8));
    const Lufia2ExecutionResult result = Lufia2BattleEffectRepeat(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x819552u &&
        Read(&bus, EFFECT_POOL + slot + 7u) == expected_count &&
        Read(&bus, STREAM_POINTER) == (uint8_t)expected_stream &&
        Read(&bus, STREAM_POINTER + 1u) == (uint8_t)(expected_stream >> 8) &&
        cpu.zero == (unsigned)expected_zero && cpu.x == slot && cpu.data_bank == 0x7eu;
    if (!ok)
        fprintf(stderr, "repeat failed start=$%02X count=$%02X stream=$%02X%02X Z=%u\n",
                start, Read(&bus, EFFECT_POOL + slot + 7u),
                Read(&bus, STREAM_POINTER + 1u), Read(&bus, STREAM_POINTER), cpu.zero);
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int final = RunRepeat(1u, 0u, 0x8123u, 0x9000u, 0x8123u, 1);
    const int repeat = RunRepeat(2u, 1u, 0x8123u, 0x9000u, 0x9000u, 0);
    const int underflow = RunRepeat(0u, 0xffu, 0x8123u, 0x9000u, 0x9000u, 0);
    if (!final || !repeat || !underflow) {
        fprintf(stderr, "battle effect repeat checks: final=%d repeat=%d zero-underflow=%d\n",
                final, repeat, underflow);
        return 1;
    }
    puts("battle effect repeat checks: 3 passed (final exit, loop target, zero underflow)");
    return 0;
}
