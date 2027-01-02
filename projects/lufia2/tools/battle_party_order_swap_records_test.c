#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_commands.c"

enum { BUS_SIZE = 1 << 24, FORMATION_PICK_A_ADDR = 0x7e09f4u,
       FORMATION_PICK_B_ADDR = 0x7e09f5u, PARTY_SLOTS = 4u,
       ICON_SLOTS = 5u, ICON_ROW_BYTES = 4u };

typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint32_t WramAddress7e(uint16_t address) {
    return 0x7e0000u | address;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (uint8_t from = 0u; from < PARTY_SLOTS; ++from) {
        for (uint8_t to = (uint8_t)(from + 1u); to < PARTY_SLOTS; ++to) {
            uint8_t ids[PARTY_SLOTS];
            uint16_t pointers[PARTY_SLOTS];
            uint8_t icons[ICON_SLOTS][ICON_ROW_BYTES];
            Lufia2CpuState cpu = {0};
            for (unsigned slot = 0u; slot < PARTY_SLOTS; ++slot) {
                ids[slot] = (uint8_t)(0x20u + slot * 7u);
                pointers[slot] = (uint16_t)(0x4000u + slot * 0x31u);
                bus.bytes[WramAddress7e((uint16_t)(WRAM_BATTLE_PARTY_IDS + slot))] = ids[slot];
                bus.bytes[WramAddress7e((uint16_t)(WRAM_BATTLE_PARTY_RECORDS + slot * 2u))] =
                    (uint8_t)pointers[slot];
                bus.bytes[WramAddress7e((uint16_t)(WRAM_BATTLE_PARTY_RECORDS + slot * 2u + 1u))] =
                    (uint8_t)(pointers[slot] >> 8);
            }
            for (unsigned slot = 0u; slot < ICON_SLOTS; ++slot) {
                for (unsigned byte = 0u; byte < ICON_ROW_BYTES; ++byte) {
                    icons[slot][byte] = (uint8_t)(0x80u + slot * 8u + byte);
                    bus.bytes[WramAddress7e((uint16_t)(WRAM_BATTLE_STATUS_ICON_RECORDS +
                                      slot * ICON_ROW_BYTES + byte))] = icons[slot][byte];
                }
            }
            bus.bytes[FORMATION_PICK_A_ADDR] = from;
            bus.bytes[FORMATION_PICK_B_ADDR] = to;
            cpu.program_bank = 0x81u;
            cpu.data_bank = 0x7eu;
            cpu.stack = 0x1ff0u;
            cpu.direct_page = 0u;
            cpu.accumulator_is_8_bit = 1u;
            cpu.index_is_8_bit = 0u;

            BattleSwapPartyEntries(&memory, &cpu, WramViewOfCaller(&memory, &cpu));
            ids[from] = (uint8_t)(0x20u + to * 7u);
            ids[to] = (uint8_t)(0x20u + from * 7u);
            pointers[from] = (uint16_t)(0x4000u + to * 0x31u);
            pointers[to] = (uint16_t)(0x4000u + from * 0x31u);
            for (unsigned slot = 0u; slot < PARTY_SLOTS; ++slot) {
                if (bus.bytes[WramAddress7e((uint16_t)(WRAM_BATTLE_PARTY_IDS + slot))] != ids[slot] ||
                    WramRead16At(WramViewOfCaller(&memory, &cpu), WRAM_BATTLE_PARTY_RECORDS,
                                 (uint16_t)(slot * 2u)) != pointers[slot]) {
                    fprintf(stderr, "party ID/pointer swap mismatch: pair %u/%u slot %u\n",
                            from, to, slot);
                    free(bus.bytes);
                    return 1;
                }
            }
            for (unsigned slot = 0u; slot < ICON_SLOTS; ++slot) {
                const unsigned expected_source = slot == from ? to : slot == to ? from : slot;
                for (unsigned byte = 0u; byte < ICON_ROW_BYTES; ++byte) {
                    const uint8_t actual = bus.bytes[WramAddress7e((uint16_t)(
                        WRAM_BATTLE_STATUS_ICON_RECORDS + slot * ICON_ROW_BYTES + byte))];
                    if (actual != icons[expected_source][byte]) {
                        fprintf(stderr, "icon record swap mismatch: pair %u/%u slot %u byte %u\n",
                                from, to, slot, byte);
                        free(bus.bytes);
                        return 1;
                    }
                }
            }
            if (cpu.stack != 0x1ff0u || cpu.data_bank != 0x7eu ||
                cpu.accumulator_is_8_bit != 0u) {
                fprintf(stderr, "CPU return state mismatch: pair %u/%u S=$%04X DB=$%02X M=%u\n",
                        from, to, cpu.stack, cpu.data_bank, cpu.accumulator_is_8_bit);
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    free(bus.bytes);
    printf("battle party order record swap: %u pairs passed (IDs, pointers, four-byte icons, caller stack/DB)\n",
           checks);
    return 0;
}
