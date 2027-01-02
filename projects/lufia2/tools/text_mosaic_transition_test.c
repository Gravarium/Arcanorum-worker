#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_state_commands.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, SCRIPT_BANK = 0x09b9u,
       TEST_HANDLER_MOSAIC = 0xba00u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

int main(void) {
    Bus bus = {.bytes = malloc(BUS_SIZE)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned initial = 0u; initial < 256u; ++initial) {
        for (uint32_t address = 0x7fd0e0u; address <= 0x7fd100u; ++address)
            bus.bytes[address] = (uint8_t)(initial + address);
        for (uint32_t address = WRAM + 0x0570u; address <= WRAM + 0x0590u; ++address)
            bus.bytes[address] = (uint8_t)(initial ^ address);
        for (uint32_t address = WRAM + 0x0990u; address <= WRAM + 0x09b0u; ++address)
            bus.bytes[address] = (uint8_t)(initial + (address >> 1));
        bus.bytes[WRAM + SCRIPT_BANK] = 0x80u;

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x80u;
        cpu.data_bank = 0x80u;
        cpu.stack = 0x1ff0u;
        cpu.x = 0x1234u;
        cpu.y = 0x5678u;
        cpu.accumulator_is_8_bit = 1u;
        if (!Lufia2TextExecuteStateCommand(&memory, &cpu, TEST_HANDLER_MOSAIC) ||
            bus.bytes[WRAM + SCRIPT_BANK] != 0x80u ||
            bus.bytes[WRAM + 0x0582u] != 0u ||
            bus.bytes[WRAM + 0x0581u] != 0x88u ||
            bus.bytes[WRAM + 0x09aau] != 1u ||
            bus.bytes[0x7fd0f2u] != 0xf8u ||
            bus.bytes[0x7fd0f3u] != 0u ||
            cpu.accumulator != 0x88u || cpu.x != 0x1234u || cpu.y != 0x5678u ||
            cpu.stack != 0x1ff0u || cpu.program_bank != 0x80u || cpu.data_bank != 0x80u ||
            !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.direct_page) {
            fprintf(stderr, "mosaic transition failed for initial byte $%02X\n", initial);
            free(bus.bytes);
            return 1;
        }
        for (uint32_t address = 0x7fd0e0u; address <= 0x7fd100u; ++address) {
            if (address != 0x7fd0f2u && address != 0x7fd0f3u &&
                bus.bytes[address] != (uint8_t)(initial + address)) {
                fprintf(stderr, "unexpected extended-WRAM write at $%06X\n", address);
                free(bus.bytes);
                return 1;
            }
        }
        for (uint32_t address = WRAM + 0x0570u; address <= WRAM + 0x0590u; ++address) {
            if (address != WRAM + 0x0581u && address != WRAM + 0x0582u &&
                bus.bytes[address] != (uint8_t)(initial ^ address)) {
                fprintf(stderr, "unexpected low-WRAM write at $%06X\n", address);
                free(bus.bytes);
                return 1;
            }
        }
        for (uint32_t address = WRAM + 0x0990u; address <= WRAM + 0x09b0u; ++address) {
            if (address != WRAM + 0x09aau &&
                bus.bytes[address] != (uint8_t)(initial + (address >> 1))) {
                fprintf(stderr, "unexpected state-WRAM write at $%06X\n", address);
                free(bus.bytes);
                return 1;
            }
        }
    }
    free(bus.bytes);
    puts("text mosaic-transition command: 256 initial-byte patterns passed; five target bytes and surrounding canaries verified");
    return 0;
}
