#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, WAIT_ENTRY = 0x808084u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int Run(uint32_t entry, uint8_t pending, uint8_t zero,
               uint32_t expected_pc) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.bytes[0x6au] = pending;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 1u;
    cpu.zero = zero;
    const Lufia2ExecutionResult result =
        Lufia2BootNmiWaitStep(&memory, &cpu, entry);
    const int okay = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == expected_pc && cpu.program_bank == 0x80u &&
        cpu.zero == (entry == WAIT_ENTRY ? !pending : zero);
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!Run(WAIT_ENTRY, 0u, 1u, WAIT_ENTRY + 2u) ||
        !Run(WAIT_ENTRY, 1u, 0u, WAIT_ENTRY + 2u) ||
        !Run(WAIT_ENTRY + 2u, 0u, 1u, WAIT_ENTRY + 4u) ||
        !Run(WAIT_ENTRY + 2u, 1u, 0u, WAIT_ENTRY)) return 1;
    puts("boot NMI wait checks: passed (probe continuation and pending/clear back-edge selection)");
    return 0;
}
