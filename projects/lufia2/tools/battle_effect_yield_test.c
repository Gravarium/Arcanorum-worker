#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    EFFECT_POOL = 0x7e0000u,
    STREAM_POINTER = 0x00c3u
};
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static int RunYield(uint16_t stream, uint8_t reload, uint8_t old_timer, int consume_delay) {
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
    Write(&bus, STREAM_POINTER, (uint8_t)stream);
    Write(&bus, STREAM_POINTER + 1u, (uint8_t)(stream >> 8));
    Write(&bus, STREAM_POINTER + 2u, 0x95u);
    Write(&bus, 0x958123u, reload);
    Write(&bus, EFFECT_POOL + slot + 2u, reload);
    Write(&bus, EFFECT_POOL + slot + 3u, 0x55u);
    Write(&bus, EFFECT_POOL + slot + 4u, 0xaau);
    Write(&bus, EFFECT_POOL + slot + 1u, old_timer);
    if (consume_delay) {
        const Lufia2ExecutionResult delay = Lufia2BattleEffectDelay(&memory, &cpu);
        if (delay.flow != LUFIA2_EXECUTION_RETURNED || delay.pc != 0x81918eu ||
            Read(&bus, STREAM_POINTER) != (uint8_t)(stream + 1u) ||
            Read(&bus, STREAM_POINTER + 1u) != (uint8_t)((stream + 1u) >> 8)) {
            free(bus.bytes);
            return 0;
        }
    }
    const uint16_t resume = (uint16_t)(stream + (consume_delay ? 1u : 0u));
    SimulateJsrFrame(&memory, &cpu, 0x8c57u);
    const Lufia2ExecutionResult result = Lufia2BattleEffectYield(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x818c59u &&
        Read(&bus, EFFECT_POOL + slot + 3u) == (uint8_t)resume &&
        Read(&bus, EFFECT_POOL + slot + 4u) == (uint8_t)(resume >> 8) &&
        Read(&bus, EFFECT_POOL + slot + 1u) == reload &&
        Read(&bus, EFFECT_POOL + slot + 2u) == reload &&
        cpu.accumulator == (uint16_t)((resume & 0xff00u) | reload) &&
        cpu.data_bank == 0x7eu && cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr,
            "yield failed stream=$%04X reload=$%02X timer=$%02X saved=$%02X%02X result=%u/$%06X stack=$%04X\n",
            stream, reload, Read(&bus, EFFECT_POOL + slot + 1u),
            Read(&bus, EFFECT_POOL + slot + 4u), Read(&bus, EFFECT_POOL + slot + 3u),
            result.flow, result.pc, cpu.stack);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    const int ordinary = RunYield(0x8123u, 5u, 9u, 1);
    const int zero_delay = RunYield(0xffffu, 0u, 0x7fu, 0);
    if (!ordinary || !zero_delay) {
        fprintf(stderr, "battle effect yield checks: ordinary=%d zero-delay-wrap=%d\n",
                ordinary, zero_delay);
        return 1;
    }
    puts("battle effect yield checks: 2 passed (delay operand→yield cursor, timer reload, call-frame return)");
    return 0;
}
