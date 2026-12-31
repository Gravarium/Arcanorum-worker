#include "core/cpu_internal.h"
#include "lufia2/party.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24 };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) | ((uint16_t)Read(bus, address + 1u) << 8u));
}

static int RunCase(uint8_t context, uint16_t expected_dp) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x82u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;

    Write(&bus, 0x820a7fu, context);
    Write16(&bus, 0x0000c1u, 0x1234u);
    Write(&bus, 0x7ff1a3u, 1u); /* level one keeps the synthetic growth walk bounded */

    const Lufia2ExecutionResult forms = Lufia2CapsuleSetForms(&memory, &cpu);
    const Lufia2ExecutionResult stats = Lufia2CapsuleLoadStats(&memory, &cpu);
    const uint32_t expected_stats_pc = context == 7u ? 0x82c2adu : 0x82c26au;
    const int okay = forms.flow == LUFIA2_EXECUTION_RETURNED &&
        forms.pc == 0x82c539u && stats.flow == LUFIA2_EXECUTION_RETURNED &&
        stats.pc == expected_stats_pc && Read16(&bus, 0x0000c1u) == expected_dp &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x82u;
    if (!okay)
        fprintf(stderr,
                "capsule context=%u stored=%u forms=(%u,$%06x) stats=(%u,$%06x) C1=$%04x S=$%04x DB=$%02x\n",
                context, Read(&bus, 0x820a7fu), (unsigned)forms.flow, forms.pc, (unsigned)stats.flow,
                stats.pc, Read16(&bus, 0x0000c1u), cpu.stack, cpu.data_bank);
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!RunCase(6u, 0x1234u) || !RunCase(7u, 0x10dfu))
        return 1;
    puts("capsule stat context gate checks: 2 passed (context 6 preserves C1; context 7 loads capsule block $10DF)");
    return 0;
}
