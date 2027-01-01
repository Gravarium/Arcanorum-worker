#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    QUEUE = 0x7e1a8fu,
    ROW_BYTES = 6u,
    ROW_COUNT = 16u
};

typedef struct Bus {
    uint8_t *bytes;
    unsigned reads;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    ++bus->reads;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static void SetRows(Bus *bus, uint16_t occupied_mask) {
    for (unsigned row = 0u; row < ROW_COUNT; ++row) {
        const uint16_t word = (occupied_mask & (1u << row)) ? 0x1234u : 0u;
        const uint32_t address = QUEUE + row * ROW_BYTES;
        Write(bus, address, (uint8_t)word);
        Write(bus, address + 1u, (uint8_t)(word >> 8));
    }
}

static Lufia2CpuState InitCpu(uint8_t index_is_8_bit) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = index_is_8_bit;
    return cpu;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u), .reads = 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    Lufia2CpuState cpu;
    Lufia2ExecutionResult result;

    SetRows(&bus, 0xfffeu);
    cpu = InitCpu(0u);
    result = Lufia2BattleVramQueueSlot(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85ecefu ||
        cpu.y != 0u) {
        fprintf(stderr, "first free row mismatch: flow=%u pc=$%06X Y=$%04X\n",
                result.flow, result.pc, cpu.y);
        free(bus.bytes);
        return 1;
    }
    ++checks;

    SetRows(&bus, 0xffffu);
    const uint32_t last_row = QUEUE + (ROW_COUNT - 1u) * ROW_BYTES;
    Write(&bus, last_row, 0u);
    Write(&bus, last_row + 1u, 0u);
    cpu = InitCpu(0u);
    result = Lufia2BattleVramQueueSlot(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x85ecefu ||
        cpu.y != (ROW_COUNT - 1u) * ROW_BYTES) {
        fprintf(stderr, "last free row mismatch: flow=%u pc=$%06X Y=$%04X\n",
                result.flow, result.pc, cpu.y);
        free(bus.bytes);
        return 1;
    }
    ++checks;

    SetRows(&bus, 0xffffu);
    cpu = InitCpu(0u);
    result = Lufia2BattleVramQueueSlot(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != 0x85eceeu ||
        cpu.resume_pc != 0x85eceeu || cpu.y != ROW_COUNT * ROW_BYTES) {
        fprintf(stderr, "full queue mismatch: flow=%u pc=$%06X resume=$%06X Y=$%04X\n",
                result.flow, result.pc, cpu.resume_pc, cpu.y);
        free(bus.bytes);
        return 1;
    }
    ++checks;

    const unsigned reads_before_guard = bus.reads;
    cpu = InitCpu(1u);
    result = Lufia2BattleVramQueueSlot(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != 0x85ecdbu ||
        cpu.resume_pc != 0x85ecdbu || bus.reads != reads_before_guard) {
        fprintf(stderr, "X8 guard mismatch: flow=%u pc=$%06X reads=%u/%u\n",
                result.flow, result.pc, bus.reads, reads_before_guard);
        free(bus.bytes);
        return 1;
    }
    ++checks;

    free(bus.bytes);
    printf("battle VRAM queue slot: %u first/last/full/width checks passed\n", checks);
    return 0;
}
