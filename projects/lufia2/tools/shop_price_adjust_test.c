#include "core/cpu_internal.h"
#include "lufia2/menu.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24 };
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void WriteWram(Bus *bus, uint32_t address, uint8_t value) {
    bus->bytes[0x7e0000u | address] = value;
}
static void WriteWram16(Bus *bus, uint32_t address, uint16_t value) {
    WriteWram(bus, address, (uint8_t)value);
    WriteWram(bus, address + 1u, (uint8_t)(value >> 8u));
}

static int CheckPrice(const Lufia2Memory *memory, const Bus *bus,
                      uint16_t price, uint16_t expected) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x82u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.x = price;
    cpu.y = 0x4567u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2AdjustPurchasePrice(memory, &cpu);
    (void)bus;
    return result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x82994du && cpu.x == expected && cpu.y == 0x4567u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    WriteWram(&bus, WRAM_MENU_PRICE_ADJUST_MODE, 0u);
    unsigned checks = 0u;
    for (uint32_t price = 0u; price <= 0xffffu; ++price) {
        if (!CheckPrice(&memory, &bus, (uint16_t)price,
                        (uint16_t)((price + 1u) >> 1u))) {
            fprintf(stderr, "FAIL unconditional half price input=$%04X\n",
                    (unsigned)price);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }

    WriteWram(&bus, WRAM_MENU_PRICE_ADJUST_MODE, 1u);
    WriteWram(&bus, WRAM_MENU_PARTY_MEMBER_COUNT, 1u);
    WriteWram(&bus, WRAM_MENU_PARTY_FIRST_ID, 1u);
    WriteWram16(&bus, WRAM_MENU_PRICE_DISCOUNT_ITEM, 0x0167u);
    if (!CheckPrice(&memory, &bus, 1001u, 501u)) goto fail;
    ++checks;
    WriteWram16(&bus, WRAM_MENU_PRICE_DISCOUNT_ITEM, 0x0166u);
    if (!CheckPrice(&memory, &bus, 1001u, 1001u)) goto fail;
    ++checks;
    WriteWram16(&bus, WRAM_MENU_PRICE_DISCOUNT_ITEM, 0x0167u);
    WriteWram(&bus, WRAM_MENU_PARTY_FIRST_ID, 2u);
    if (!CheckPrice(&memory, &bus, 1001u, 1001u)) goto fail;
    ++checks;
    WriteWram(&bus, WRAM_MENU_PRICE_ADJUST_MODE, 0u);
    if (!CheckPrice(&memory, &bus, 1001u, 501u)) goto fail;
    ++checks;

    printf("purchase-price adjustment: %u checks passed (all 65,536 inputs, ceil-half rounding and discount gates)\n",
           checks);
    free(bus.bytes);
    return 0;

fail:
    fprintf(stderr, "FAIL conditional price adjustment gate\n");
    free(bus.bytes);
    return 1;
}
