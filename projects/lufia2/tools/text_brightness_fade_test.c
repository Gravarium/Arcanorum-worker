#include "core/cpu_internal.h"
#include "lufia2/text.h"
#include "system/wram.h"
#include "text/text_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/text/text_state_commands.c"

enum { BUS_SIZE = 1 << 24, WRAM = 0x7e0000u, SCRIPT_BANK = 0x09b9u,
       OPERAND_ADDRESS = 0x808100u, FADE_OUT = 0xb9b2u, FADE_IN = 0xb9dau };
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
    for (unsigned fade = 0u; fade < 2u; ++fade) {
        const uint16_t handler = fade ? FADE_IN : FADE_OUT;
        const uint8_t effect_bit = fade ? 0x02u : 0x01u;
        const uint8_t start_brightness = fade ? 0u : 15u;
        for (unsigned flags = 0u; flags < 256u; ++flags) {
            for (unsigned operand = 0u; operand < 256u; ++operand) {
                bus.bytes[WRAM + SCRIPT_BANK] = 0x80u;
                bus.bytes[OPERAND_ADDRESS] = (uint8_t)operand;
                bus.bytes[WRAM + WRAM_SCREEN_EFFECTS] = (uint8_t)flags;
                Lufia2CpuState cpu = {0};
                cpu.program_bank = 0x80u;
                cpu.data_bank = 0x80u;
                cpu.stack = 0x1ff0u;
                cpu.y = 0x8100u;
                cpu.accumulator_is_8_bit = 1u;
                const bool handled = Lufia2TextExecuteStateCommand(&memory, &cpu, handler);
                const uint8_t expected_flags = (uint8_t)(flags | effect_bit);
                if (!handled || bus.bytes[WRAM_FIELD_FADE_FRAMES_PER_STEP] !=
                        (uint8_t)(operand & 0x0fu) ||
                    bus.bytes[WRAM_FIELD_FADE_BRIGHTNESS_STEP] !=
                        (uint8_t)(operand >> 4) ||
                    bus.bytes[WRAM_FIELD_FADE_BRIGHTNESS] != start_brightness ||
                    bus.bytes[WRAM_FIELD_FADE_FRAME_COUNTER] != 0u ||
                    bus.bytes[WRAM + WRAM_SCREEN_EFFECTS] != expected_flags ||
                    cpu.y != 0x8101u || cpu.stack != 0x1ff0u ||
                    cpu.program_bank != 0x80u || cpu.data_bank != 0x80u ||
                    !cpu.accumulator_is_8_bit || cpu.index_is_8_bit || cpu.direct_page) {
                    fprintf(stderr, "fade=%u flags=$%02X operand=$%02X handled=%u frames=$%02X step=$%02X brightness=$%02X counter=$%02X effects=$%02X expected=$%02X Y=$%04X S=$%04X\n",
                        fade, flags, operand, handled,
                        bus.bytes[WRAM_FIELD_FADE_FRAMES_PER_STEP],
                        bus.bytes[WRAM_FIELD_FADE_BRIGHTNESS_STEP],
                        bus.bytes[WRAM_FIELD_FADE_BRIGHTNESS],
                        bus.bytes[WRAM_FIELD_FADE_FRAME_COUNTER],
                        bus.bytes[WRAM + WRAM_SCREEN_EFFECTS], expected_flags,
                        cpu.y, cpu.stack);
                    free(bus.bytes);
                    return 1;
                }
                ++checks;
            }
        }
    }
    free(bus.bytes);
    printf("text brightness fade: %u checks passed (fade in/out × all operand and screen-effect bytes)\n", checks);
    return 0;
}
