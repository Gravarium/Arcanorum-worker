#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_state_commands.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, SCRIPT_BANK = 0x09b9u,
       OPERAND_ADDRESS = 0x808100u, ACTOR_CONTROL = 0x09a6u,
       TEST_HANDLER_ACTOR_CONTROL = 0xadecu };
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
    for (unsigned initial = 0u; initial < 256u; ++initial) {
        for (unsigned operand = 0u; operand < 256u; ++operand) {
            bus.bytes[WRAM + SCRIPT_BANK] = 0x80u;
            bus.bytes[OPERAND_ADDRESS] = (uint8_t)operand;
            bus.bytes[WRAM + ACTOR_CONTROL] = (uint8_t)initial;
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x80u;
            cpu.data_bank = 0x80u;
            cpu.stack = 0x1ff0u;
            cpu.y = 0x8100u;
            cpu.accumulator_is_8_bit = 1u;
            const bool handled = Lufia2TextExecuteStateCommand(
                &memory, &cpu, TEST_HANDLER_ACTOR_CONTROL);
            const uint8_t expected = operand == 0u ?
                (uint8_t)(initial | 1u) : (uint8_t)(initial & 0xfeu);
            if (!handled || bus.bytes[WRAM + ACTOR_CONTROL] != expected ||
                cpu.y != 0x8101u || cpu.stack != 0x1ff0u ||
                cpu.program_bank != 0x80u || cpu.data_bank != 0x80u ||
                !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.direct_page) {
                fprintf(stderr, "initial=$%02X operand=$%02X handled=%u got=$%02X expected=$%02X Y=$%04X S=$%04X\n",
                        initial, operand, handled, bus.bytes[WRAM + ACTOR_CONTROL],
                        expected, cpu.y, cpu.stack);
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    free(bus.bytes);
    printf("text actor-control command: %u checks passed (all control-state/operand byte pairs)\n", checks);
    return 0;
}
