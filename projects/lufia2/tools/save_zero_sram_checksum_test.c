#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1u << 24,
    SRAM_BASE = 0x700000u,
    SLOT_BYTES = 0x0800u,
    SAVE_CHECKSUM_DP = 0x56u,
    STACK_TOP = 0x1ff0u,
    ERASED_SLOT_SUM = 0x6502u
};

typedef struct TestBus { uint8_t *bytes; } TestBus;

static uint8_t ReadByte(void *context, uint32_t address) {
    TestBus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void WriteByte(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t ResolveChild(void *context, Lufia2CpuState *cpu,
                            uint32_t target, uint32_t site,
                            uint8_t frame_size) {
    TestBus *bus = context;
    (void)site;
    if (target != 0x8091d3u || frame_size != 2u)
        return 0u;
    const Lufia2Memory memory = {ReadByte, WriteByte, bus, NULL, NULL};
    const Lufia2ExecutionResult result =
        Lufia2ResolveSaveFileAddress(&memory, cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x8091deu)
        return 0u;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    return 1u;
}

int main(void) {
    TestBus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {ReadByte, WriteByte, &bus, NULL, NULL};
    unsigned checks = 0u;

    for (uint8_t slot = 0u; slot < 4u; ++slot) {
        Lufia2CpuState cpu = {0};
        const uint32_t base = SRAM_BASE + (uint32_t)slot * SLOT_BYTES;
        cpu.program_bank = 0x80u;
        cpu.data_bank = 0x7eu;
        cpu.accumulator = slot;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        cpu.stack = STACK_TOP;

        const Lufia2ExecutionResult result =
            Lufia2SaveFileChecksum(&memory, &cpu, ResolveChild, &bus);
        const uint16_t computed = (uint16_t)(bus.bytes[SAVE_CHECKSUM_DP] |
            ((uint16_t)bus.bytes[SAVE_CHECKSUM_DP + 1u] << 8));
        const uint16_t stored = (uint16_t)(bus.bytes[base + 2u] |
            ((uint16_t)bus.bytes[base + 3u] << 8));
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x80911bu ||
            computed != ERASED_SLOT_SUM || stored != 0u ||
            cpu.stack != STACK_TOP || cpu.data_bank != 0x7eu) {
            fprintf(stderr,
                    "slot %u: flow=%u pc=$%06X computed=$%04X stored=$%04X stack=$%04X DB=$%02X\n",
                    slot, result.flow, result.pc, computed, stored,
                    cpu.stack, cpu.data_bank);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }

    printf("zero SRAM checksum test: %u slots produce $6502 against stored $0000\n",
           checks);
    free(bus.bytes);
    return 0;
}
