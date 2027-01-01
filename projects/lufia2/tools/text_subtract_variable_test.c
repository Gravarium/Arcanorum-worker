#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_state_commands.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, SCRIPT_BANK = 0x09b9u,
       OPERAND_ADDRESS = 0x808100u, TEST_TEXT_VARIABLES = 0x079eu,
       TEST_HANDLER_SUBTRACT_VARIABLE = 0xa3ffu };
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
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned selector = 0u; selector < 256u; ++selector) {
        const uint32_t target = WRAM + TEST_TEXT_VARIABLES + selector;
        for (unsigned initial = 0u; initial < 256u; ++initial) {
            for (unsigned operand = 0u; operand < 256u; ++operand) {
                bus.bytes[WRAM + SCRIPT_BANK] = 0x80u;
                bus.bytes[OPERAND_ADDRESS] = (uint8_t)selector;
                bus.bytes[OPERAND_ADDRESS + 1u] = (uint8_t)operand;
                bus.bytes[target] = (uint8_t)initial;
                if (selector > 0u) bus.bytes[target - 1u] = 0xa7u;
                if (selector < 255u) bus.bytes[target + 1u] = 0x5du;

                Lufia2CpuState cpu = {0};
                cpu.program_bank = 0x80u;
                cpu.data_bank = 0x80u;
                cpu.stack = 0x1ff0u;
                cpu.y = 0x8100u;
                cpu.accumulator_is_8_bit = 1u;
                const bool handled = Lufia2TextExecuteStateCommand(
                    &memory, &cpu, TEST_HANDLER_SUBTRACT_VARIABLE);
                const uint8_t expected = (uint8_t)(initial - operand);
                if (!handled || bus.bytes[target] != expected || cpu.x != selector ||
                    cpu.y != 0x8102u || cpu.stack != 0x1ff0u ||
                    cpu.program_bank != 0x80u || cpu.data_bank != 0x80u ||
                    !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.direct_page ||
                    (selector > 0u && bus.bytes[target - 1u] != 0xa7u) ||
                    (selector < 255u && bus.bytes[target + 1u] != 0x5du)) {
                    fprintf(stderr, "text variable selector=$%02X initial=$%02X operand=$%02X got=$%02X expected=$%02X X=$%04X Y=$%04X S=$%04X\n",
                        selector, initial, operand, bus.bytes[target], expected,
                        cpu.x, cpu.y, cpu.stack);
                    free(bus.bytes);
                    return 1;
                }
                ++checks;
            }
        }
    }
    free(bus.bytes);
    printf("text subtract-variable command: %u selector/initial/operand combinations passed; neighboring variable bytes and CPU/stack/cursor state preserved\n", checks);
    return 0;
}
