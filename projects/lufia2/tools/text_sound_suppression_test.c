#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_state_commands.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, SCRIPT_BANK = 0x09b9u,
       SCRIPT_POINTER = 0x09b7u, OPERAND_ADDRESS = 0x808100u,
       TEST_HANDLER_SOUND_SUPPRESSION = 0xac73u };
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
    bus.bytes[WRAM + SCRIPT_BANK] = 0x80u;
    for (unsigned flags = 0u; flags < 256u; ++flags) {
        for (unsigned operand = 0u; operand < 256u; ++operand) {
            bus.bytes[WRAM + WRAM_FIELD_MAP_FLAGS] = (uint8_t)flags;
            bus.bytes[OPERAND_ADDRESS] = (uint8_t)operand;
            bus.bytes[WRAM + SCRIPT_POINTER] = 0u;
            bus.bytes[WRAM + SCRIPT_POINTER + 1u] = 0x81u;
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x80u;
            cpu.data_bank = 0x80u;
            cpu.stack = 0x1ff0u;
            cpu.y = 0x8100u;
            cpu.accumulator_is_8_bit = 1u;
            const bool handled = Lufia2TextExecuteStateCommand(
                &memory, &cpu, TEST_HANDLER_SOUND_SUPPRESSION);
            uint8_t expected = (uint8_t)flags;
            if (operand == 0xffu) expected &= 0xfdu;
            else expected |= 0x02u;
            if (!handled || bus.bytes[WRAM + WRAM_FIELD_MAP_FLAGS] != expected ||
                cpu.y != 0x8101u || cpu.stack != 0x1ff0u ||
                cpu.program_bank != 0x80u || cpu.data_bank != 0x80u ||
                bus.bytes[WRAM + SCRIPT_BANK] != 0x80u ||
                !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.direct_page) {
                fprintf(stderr, "flags=$%02X operand=$%02X handled=%u got=$%02X expected=$%02X Y=$%04X S=$%04X PB/DB=$%02X/$%02X\n",
                        flags, operand, handled, bus.bytes[WRAM + WRAM_FIELD_MAP_FLAGS],
                        expected, cpu.y, cpu.stack, cpu.program_bank, cpu.data_bank);
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    free(bus.bytes);
    printf("text sound-suppression command: %u checks passed (all map-flag bytes × all operand bytes; ordinary pointer step at Y=$8100)\n", checks);
    return 0;
}
