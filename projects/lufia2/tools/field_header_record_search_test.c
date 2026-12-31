#include "lufia2/field.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    HEADER_WORKSPACE = 0x7ef000u,
    HEADER_LIST_INDEX = 2u,
    TARGET_ID = 0x15u,
    RECORD_STRIDE = 0x0fu,
    START_OFFSET = 0x02f8u
};

typedef struct Bus {
    uint8_t *bytes;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static void PrepareCpu(Lufia2CpuState *cpu) {
    memset(cpu, 0, sizeof(*cpu));
    cpu->accumulator = (uint16_t)(((uint16_t)RECORD_STRIDE << 8u) | TARGET_ID);
    cpu->x = HEADER_LIST_INDEX;
    cpu->stack = 0x1ff0u;
    cpu->data_bank = 0x80u;
    cpu->program_bank = 0x80u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->index_is_8_bit = 0u;
}

static int CheckFound(Bus *bus, const Lufia2Memory *memory) {
    Lufia2CpuState cpu;
    PrepareCpu(&cpu);
    Write(bus, HEADER_WORKSPACE + HEADER_LIST_INDEX, (uint8_t)START_OFFSET);
    Write(bus, HEADER_WORKSPACE + HEADER_LIST_INDEX + 1u,
          (uint8_t)(START_OFFSET >> 8u));
    Write(bus, HEADER_WORKSPACE + START_OFFSET, 0x07u);
    Write(bus, HEADER_WORKSPACE + START_OFFSET + RECORD_STRIDE, TARGET_ID);
    Write(bus, HEADER_WORKSPACE + START_OFFSET + RECORD_STRIDE + 1u, 0x55u);

    const Lufia2ExecutionResult result =
        Lufia2FieldFindHeaderRecord(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80bfd5u ||
        cpu.x != (uint16_t)(START_OFFSET + RECORD_STRIDE) || cpu.carry ||
        cpu.data_bank != 0x80u || cpu.stack != 0x1ff0u ||
        !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
        fprintf(stderr,
                "FAIL found flow=%u pc=$%06X X=$%04X C=%u DB=$%02X S=$%04X\n",
                (unsigned)result.flow, result.pc, cpu.x, cpu.carry,
                cpu.data_bank, cpu.stack);
        return 0;
    }
    return 1;
}

static int CheckSentinel(Bus *bus, const Lufia2Memory *memory) {
    Lufia2CpuState cpu;
    PrepareCpu(&cpu);
    Write(bus, HEADER_WORKSPACE + HEADER_LIST_INDEX, (uint8_t)START_OFFSET);
    Write(bus, HEADER_WORKSPACE + HEADER_LIST_INDEX + 1u,
          (uint8_t)(START_OFFSET >> 8u));
    Write(bus, HEADER_WORKSPACE + START_OFFSET, 0xffu);
    Write(bus, HEADER_WORKSPACE + START_OFFSET + 1u, 0x31u);

    const Lufia2ExecutionResult result =
        Lufia2FieldFindHeaderRecord(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80bfd8u ||
        cpu.x != START_OFFSET || !cpu.carry || cpu.data_bank != 0x80u ||
        cpu.stack != 0x1ff0u || !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
        fprintf(stderr,
                "FAIL sentinel flow=%u pc=$%06X X=$%04X C=%u DB=$%02X S=$%04X\n",
                (unsigned)result.flow, result.pc, cpu.x, cpu.carry,
                cpu.data_bank, cpu.stack);
        return 0;
    }
    return 1;
}

static int CheckGuardHandoff(Bus *bus, const Lufia2Memory *memory) {
    Lufia2CpuState cpu;
    PrepareCpu(&cpu);
    cpu.x = 0u;
    memset(bus->bytes + 0x7e0000u, 0u, 0x10000u);
    Write(bus, HEADER_WORKSPACE + HEADER_LIST_INDEX, 0u);
    Write(bus, HEADER_WORKSPACE + HEADER_LIST_INDEX + 1u, 0u);

    const Lufia2ExecutionResult result =
        Lufia2FieldFindHeaderRecord(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != 0x80bfbcu ||
        cpu.resume_pc != 0x80bfbcu || cpu.x != 0u ||
        cpu.data_bank != 0x7eu || cpu.stack != 0x1fefu ||
        cpu.program_bank != 0x80u || !cpu.accumulator_is_8_bit ||
        cpu.index_is_8_bit) {
        fprintf(stderr,
                "FAIL guard flow=%u pc=$%06X resume=$%06X X=$%04X DB=$%02X S=$%04X PB=$%02X\n",
                (unsigned)result.flow, result.pc, cpu.resume_pc, cpu.x,
                cpu.data_bank, cpu.stack, cpu.program_bank);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    if (!CheckFound(&bus, &memory) || !CheckSentinel(&bus, &memory) ||
        !CheckGuardHandoff(&bus, &memory)) {
        free(bus.bytes);
        return 1;
    }
    printf("header record search checks: 3 passed (15-byte stride across page boundary, sentinel carry, 65,536-record guard handoff)\n");
    free(bus.bytes);
    return 0;
}
