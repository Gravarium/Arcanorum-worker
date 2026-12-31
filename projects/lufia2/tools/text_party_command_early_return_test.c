#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "lufia2/party.h"
#include "text/text_internal.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    MENU_COUNT = 0x0a7au,
    MENU_IDS = 0x0a7bu,
    SCRIPT_OPERAND = 0x808100u,
    ADD_HANDLER = 0xa5c8u,
    REMOVE_HANDLER = 0xa5ffu
};

typedef struct Bus { uint8_t *bytes; } Bus;

static uint32_t Canonical(uint32_t address) {
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) && offset < 0x2000u)
        return WRAM + offset;
    return address & 0x00ffffffu;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static int Run(uint16_t handler, uint8_t operand, uint8_t menu_id,
               uint8_t scene_id) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x80u;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x8100u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[SCRIPT_OPERAND] = operand;
    bus.bytes[WRAM + MENU_COUNT] = 1u;
    for (unsigned slot = 0u; slot < 4u; ++slot)
        bus.bytes[WRAM + MENU_IDS + slot] = 0xffu;
    bus.bytes[WRAM + MENU_IDS] = menu_id;
    for (unsigned slot = 0u; slot < WRAM_SCENE_PARTY_IDS_COUNT; ++slot)
        bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS + slot] = 0xffu;
    bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS] = scene_id;

    const uint32_t next = Lufia2TextExecutePartyCommand(&memory, &cpu, handler);
    const int ok = next == LUFIA2_TEXT_COMMAND_NEXT && cpu.y == 0x8101u &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u &&
        bus.bytes[WRAM + MENU_COUNT] == 1u &&
        bus.bytes[WRAM + MENU_IDS] == menu_id &&
        bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS] == scene_id;
    if (!ok)
        fprintf(stderr,
                "handler=$%04X operand=$%02X next=$%08X Y=$%04X S=$%04X menu=%u scene=%u\n",
                handler, operand, next, cpu.y, cpu.stack,
                bus.bytes[WRAM + MENU_IDS],
                bus.bytes[WRAM + WRAM_SCENE_PARTY_IDS]);
    free(bus.bytes);
    return ok;
}

int main(void) {
    /* Add is duplicate in both lists; remove is absent from both lists. */
    if (!Run(ADD_HANDLER, 0x12u, 0x12u, 0x12u) ||
        !Run(REMOVE_HANDLER, 0x34u, 0x12u, 0x12u))
        return 1;
    puts("text party early returns: 2 passed (duplicate add; missing remove)");
    return 0;
}
