#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_state_commands.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, SCRIPT_BANK = 0x09b9u, OPERAND_ADDRESS = 0x808100u,
       SELECTOR_LOW = 0x09e6u, SELECTOR_CLEAR = 0x09e7u,
       REGION_X = 0x05c0u, REGION_Y = 0x05c1u,
       TEST_HANDLER_REGION_COORDINATES = 0xabf9u };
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
        for (unsigned next = 0u; next < 256u; ++next) {
            bus.bytes[OPERAND_ADDRESS] = (uint8_t)selector;
            bus.bytes[OPERAND_ADDRESS + 1u] = (uint8_t)next;
            bus.bytes[WRAM + SELECTOR_LOW] = 0xa5u;
            bus.bytes[WRAM + SELECTOR_CLEAR] = 0x5au;
            bus.bytes[WRAM + REGION_X] = 0xc3u;
            bus.bytes[WRAM + REGION_Y] = 0x3cu;
            bus.bytes[WRAM + SCRIPT_BANK] = 0x80u;
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x80u;
            cpu.data_bank = 0x80u;
            cpu.stack = 0x1ff0u;
            cpu.y = 0x8100u;
            cpu.accumulator_is_8_bit = 1u;
            const bool handled = Lufia2TextExecuteStateCommand(
                &memory, &cpu, TEST_HANDLER_REGION_COORDINATES);
            const int low_path = selector < 2u;
            const uint8_t expected_low = low_path ? (uint8_t)next : 0xa5u;
            const uint8_t expected_clear = low_path ? 0u : 0x5au;
            const uint8_t expected_x = low_path ? 0xc3u : (uint8_t)selector;
            const uint8_t expected_y = low_path ? 0x3cu : (uint8_t)next;
            if (!handled || bus.bytes[WRAM + SELECTOR_LOW] != expected_low ||
                bus.bytes[WRAM + SELECTOR_CLEAR] != expected_clear ||
                bus.bytes[WRAM + REGION_X] != expected_x ||
                bus.bytes[WRAM + REGION_Y] != expected_y ||
                cpu.y != 0x8102u || cpu.stack != 0x1ff0u ||
                cpu.program_bank != 0x80u || cpu.data_bank != 0x80u ||
                !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.direct_page) {
                fprintf(stderr, "selector=$%02X next=$%02X handled=%u low=$%02X clear=$%02X region=$%02X/$%02X expected=$%02X/$%02X Y=$%04X S=$%04X\n",
                        selector, next, handled, bus.bytes[WRAM + SELECTOR_LOW],
                        bus.bytes[WRAM + SELECTOR_CLEAR], bus.bytes[WRAM + REGION_X],
                        bus.bytes[WRAM + REGION_Y], expected_x, expected_y, cpu.y, cpu.stack);
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    free(bus.bytes);
    printf("text region-coordinates command: %u checks passed (all selector/next-byte pairs; split at selector 2)\n", checks);
    return 0;
}
