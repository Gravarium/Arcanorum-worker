#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "text/text_internal.h"
#include "lufia2/field.h"

enum { BUS_SIZE = 0x1000000u, SCRIPT_BANK_BYTE = 0x09b9u };

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = (TestBus *)context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = (TestBus *)context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static void Prepare(Lufia2CpuState *cpu, uint16_t y, uint8_t m8, uint8_t x8) {
    memset(cpu, 0, sizeof(*cpu));
    cpu->y = y;
    cpu->stack = 0x1ff0u;
    cpu->data_bank = 0x92u;
    cpu->program_bank = 0x80u;
    cpu->accumulator_is_8_bit = m8;
    cpu->index_is_8_bit = x8;
}

static int CheckOrdinary8(const Lufia2Memory *memory, TestBus *bus) {
    Lufia2CpuState cpu;
    Prepare(&cpu, 0x8000u, 1u, 0u);
    bus->bytes[0x928000u] = 0xa5u;
    Lufia2TextNextByte(memory, &cpu, 0x9d34u);
    if (cpu.accumulator != 0x00a5u || cpu.y != 0x8001u || cpu.data_bank != 0x92u ||
        cpu.stack != 0x1ff0u || !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
        fprintf(stderr, "ordinary byte: A=$%04x Y=$%04x DB=$%02x S=$%04x\n",
                cpu.accumulator, cpu.y,
                cpu.data_bank, cpu.stack);
        return 0;
    }
    return 1;
}

static int CheckOrdinary16(const Lufia2Memory *memory, TestBus *bus) {
    Lufia2CpuState cpu;
    Prepare(&cpu, 0x80feu, 0u, 0u);
    bus->bytes[0x9280feu] = 0x34u;
    bus->bytes[0x9280ffu] = 0x12u;
    Lufia2TextNextByte(memory, &cpu, 0xbe05u);
    if (cpu.accumulator != 0x1234u || cpu.y != 0x80ffu || cpu.data_bank != 0x92u ||
        cpu.stack != 0x1ff0u || cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
        fprintf(stderr, "ordinary word: A=$%04x Y=$%04x DB=$%02x S=$%04x\n",
                cpu.accumulator, cpu.y,
                cpu.data_bank, cpu.stack);
        return 0;
    }
    return 1;
}

static int CheckBankWrap(const Lufia2Memory *memory, TestBus *bus) {
    Lufia2CpuState cpu;
    Prepare(&cpu, 0xffffu, 1u, 0u);
    bus->bytes[0x92ffffu] = 0x6cu;
    bus->bytes[0x9209b9u] = 0x92u;
    Lufia2TextNextByte(memory, &cpu, 0xac5du);
    if (cpu.accumulator != 0x006cu || cpu.y != 0x8000u || cpu.data_bank != 0x93u ||
        bus->bytes[0x9209b9u] != 0x93u || cpu.stack != 0x1ff0u ||
        !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
        fprintf(stderr, "bank wrap: A=$%04x Y=$%04x DB=$%02x stored=$%02x S=$%04x\n",
                cpu.accumulator, cpu.y,
                cpu.data_bank, bus->bytes[0x9209b9u], cpu.stack);
        return 0;
    }
    return 1;
}

static int CheckWordBankWrap(const Lufia2Memory *memory, TestBus *bus) {
    Lufia2CpuState cpu;
    Prepare(&cpu, 0xffffu, 0u, 0u);
    bus->bytes[0x92ffffu] = 0xbcu;
    bus->bytes[0x930000u] = 0xa1u;
    bus->bytes[0x9209b9u] = 0x92u;
    Lufia2TextNextByte(memory, &cpu, 0xbe08u);
    if (cpu.accumulator != 0xa1bcu || cpu.y != 0x8000u || cpu.data_bank != 0x93u ||
        bus->bytes[0x9209b9u] != 0x93u || cpu.stack != 0x1ff0u ||
        cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
        fprintf(stderr, "word bank wrap: A=$%04x Y=$%04x DB=$%02x stored=$%02x S=$%04x\n",
                cpu.accumulator, cpu.y, cpu.data_bank,
                bus->bytes[0x9209b9u], cpu.stack);
        return 0;
    }
    return 1;
}

static int CheckBankByteWrap(const Lufia2Memory *memory, TestBus *bus) {
    Lufia2CpuState cpu;
    Prepare(&cpu, 0xffffu, 1u, 0u);
    bus->bytes[0x92ffffu] = 0x44u;
    bus->bytes[0x9209b9u] = 0xffu;
    Lufia2TextNextByte(memory, &cpu, 0xac60u);
    if (cpu.accumulator != 0x0044u || cpu.y != 0x8000u || cpu.data_bank != 0x00u ||
        bus->bytes[0x9209b9u] != 0x00u || cpu.stack != 0x1ff0u ||
        !cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
        fprintf(stderr, "bank-byte wrap: A=$%04x Y=$%04x DB=$%02x stored=$%02x S=$%04x\n",
                cpu.accumulator, cpu.y, cpu.data_bank,
                bus->bytes[0x9209b9u], cpu.stack);
        return 0;
    }
    return 1;
}

static int CheckIndexWidthHandoff(const Lufia2Memory *memory, TestBus *bus) {
    Lufia2CpuState cpu;
    Prepare(&cpu, 0x00ffu, 1u, 1u);
    bus->bytes[0x9200ffu] = 0x3bu;
    bus->bytes[0x9209b9u] = 0xa4u;
    const Lufia2ExecutionResult result = Lufia2SceneScriptReadOperand(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_BOUNDARY || result.pc != 0x80c0ccu ||
        cpu.resume_pc != 0x80c0ccu || cpu.accumulator != 0x003bu ||
        cpu.y != 0x0000u || cpu.data_bank != 0xa5u || bus->bytes[0x9209b9u] != 0xa5u ||
        cpu.stack != 0x1ff0u || !cpu.accumulator_is_8_bit || !cpu.index_is_8_bit) {
        fprintf(stderr, "index-width handoff: flow=%u pc=$%06x resume=$%06x A=$%04x Y=$%04x DB=$%02x S=$%04x\n",
                (unsigned)result.flow, result.pc, cpu.resume_pc, cpu.accumulator,
                cpu.y, cpu.data_bank, cpu.stack);
        return 0;
    }
    return 1;
}

int main(void) {
    TestBus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    if (!CheckOrdinary8(&memory, &bus) || !CheckOrdinary16(&memory, &bus) ||
        !CheckBankWrap(&memory, &bus) || !CheckWordBankWrap(&memory, &bus) ||
        !CheckBankByteWrap(&memory, &bus) || !CheckIndexWidthHandoff(&memory, &bus)) {
        free(bus.bytes);
        return 1;
    }
    printf("text script operand cursor checks: 6 passed (8/16-bit reads, word/bank-byte wrap, 8-bit index handoff)\n");
    free(bus.bytes);
    return 0;
}
