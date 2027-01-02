#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_state_commands.c"

enum { BUS_SIZE = 1 << 24, TEST_HANDLER_NO_OPERATION = 0xb33eu };
typedef struct Bus { uint8_t *bytes; uint32_t writes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
    ++bus->writes;
}

int main(void) {
    Bus bus = {.bytes = malloc(BUS_SIZE), .writes = 0u};
    if (!bus.bytes) return 2;
    memset(bus.bytes, 0x5au, BUS_SIZE);
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};

    for (unsigned value = 0u; value < 256u; ++value) {
        Lufia2CpuState cpu = {0};
        cpu.accumulator = (uint16_t)(0xa500u | value);
        cpu.x = (uint16_t)(0x1000u + value);
        cpu.y = (uint16_t)(0x8100u + value);
        cpu.stack = (uint16_t)(0x1f10u + value % 0xedu);
        cpu.program_bank = 0x80u;
        cpu.data_bank = (uint8_t)value;
        cpu.direct_page = 0u;
        cpu.accumulator_is_8_bit = 1u;
        cpu.index_is_8_bit = 0u;
        cpu.carry = (value & 2u) != 0u;
        cpu.zero = (value & 4u) != 0u;
        cpu.negative = (value & 8u) != 0u;
        cpu.overflow = (value & 16u) != 0u;
        cpu.decimal = (value & 32u) != 0u;
        const Lufia2CpuState before = cpu;
        const uint32_t writes_before = bus.writes;
        if (!Lufia2TextExecuteStateCommand(&memory, &cpu, TEST_HANDLER_NO_OPERATION) ||
            memcmp(&cpu, &before, sizeof(cpu)) != 0 || bus.writes != writes_before) {
            fprintf(stderr, "no-operation changed state for A low byte $%02X\n", value);
            free(bus.bytes);
            return 1;
        }
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    if (Lufia2TextExecuteStateCommand(&memory, &cpu, 0xffffu) || bus.writes != 0u) {
        fputs("unknown handler was accepted or wrote memory\n", stderr);
        free(bus.bytes);
        return 1;
    }
    free(bus.bytes);
    puts("text state no-op: 256 CPU-state patterns preserved; unknown handler rejected; no bus writes");
    return 0;
}
