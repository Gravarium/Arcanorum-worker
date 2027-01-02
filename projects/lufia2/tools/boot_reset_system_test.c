#include "core/cpu_internal.h"
#include "core/snes_registers.h"
#include "lufia2/system.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24 };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int Run(uint8_t emulation) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = emulation ? 0x01f0u : 0x1ff0u;
    cpu.direct_page = 0x0200u;
    cpu.x = emulation ? 0x00a5u : 0x1234u;
    cpu.y = emulation ? 0x005au : 0x5678u;
    cpu.accumulator_is_8_bit = emulation;
    cpu.index_is_8_bit = emulation;
    const Lufia2ExecutionResult result =
        Lufia2ResetSystem(&memory, &cpu, emulation);
    const int okay = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x808035u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0u && cpu.stack == 0x1fffu && cpu.direct_page == 0u &&
        cpu.irq_disable && !cpu.decimal && cpu.accumulator == 0u &&
        cpu.accumulator_is_8_bit && cpu.index_is_8_bit &&
        bus.bytes[SNES_INIDISP] == 0x8fu &&
        bus.bytes[SNES_NMITIMEN] == 0u && bus.bytes[SNES_MDMAEN] == 0u &&
        bus.bytes[SNES_HDMAEN] == 0u &&
        bus.bytes[0x0200u + 0x6au] == 0u &&
        bus.bytes[0x0200u + 0x6fu] == 0u &&
        bus.bytes[WRAM_UNK_7E0520] == 0u;
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!Run(0u) || !Run(1u)) return 1;
    puts("boot reset checks: passed (native/emulation entry, video shutdown, stack/page and handoff)");
    return 0;
}
