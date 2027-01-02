#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/battle/battle_commands.c"

enum { BUS_SIZE = 1 << 24, PARTY_SLOTS = 4u, BLOCK_A_BYTES = 7u,
       BLOCK_B_BYTES = 6u, STATE_BYTES = 13u };

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiplier_a;
    uint16_t product;
    unsigned multiply_count;
} Bus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    if ((address >> 16) == 0u && address < 0x2000u)
        return 0x7e0000u | address;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if (address == SNES_RDMPYL) return (uint8_t)bus->product;
    if (address == SNES_RDMPYL + 1u) return (uint8_t)(bus->product >> 8);
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if (address == SNES_WRMPYA) {
        bus->multiplier_a = value;
    } else if (address == SNES_WRMPYB) {
        bus->product = (uint16_t)(bus->multiplier_a * value);
        ++bus->multiply_count;
    } else {
        bus->bytes[Canonical(address)] = value;
    }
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
            uint8_t block_a[PARTY_SLOTS][BLOCK_A_BYTES];
            uint8_t block_b[PARTY_SLOTS][BLOCK_B_BYTES];
            uint8_t state[PARTY_SLOTS][STATE_BYTES];
            Lufia2CpuState cpu = {0};
            for (unsigned slot = 0u; slot < PARTY_SLOTS; ++slot) {
                for (unsigned byte = 0u; byte < BLOCK_A_BYTES; ++byte) {
                    block_a[slot][byte] = (uint8_t)(0x10u + slot * 16u + byte);
                    bus.bytes[WramAddress7e((uint16_t)(FORMATION_BLOCK_A +
                                       slot * BLOCK_A_BYTES + byte))] = block_a[slot][byte];
                }
                for (unsigned byte = 0u; byte < BLOCK_B_BYTES; ++byte) {
                    block_b[slot][byte] = (uint8_t)(0x40u + slot * 16u + byte);
                    bus.bytes[WramAddress7e((uint16_t)(FORMATION_BLOCK_B +
                                       slot * BLOCK_B_BYTES + byte))] = block_b[slot][byte];
                }
                for (unsigned byte = 0u; byte < STATE_BYTES; ++byte) {
                    state[slot][byte] = (uint8_t)(0x80u + slot * 16u + byte);
                    bus.bytes[WramAddress7e((uint16_t)(FORMATION_STATE +
                                       slot * STATE_BYTES + byte))] = state[slot][byte];
                }
            }
            bus.bytes[WramAddress7e(FORMATION_PICK_A)] = from;
            bus.bytes[WramAddress7e(FORMATION_PICK_B)] = to;
            cpu.program_bank = 0x81u;
            cpu.data_bank = 0u;
            cpu.stack = 0x1ff0u;
            cpu.direct_page = 0u;
            cpu.accumulator_is_8_bit = 1u;
            cpu.index_is_8_bit = 0u;
            bus.multiply_count = 0u;

            BattleSwapFormationBlocks(&memory, &cpu);
            for (unsigned slot = 0u; slot < PARTY_SLOTS; ++slot) {
                const unsigned source = slot == from ? to : slot == to ? from : slot;
                for (unsigned byte = 0u; byte < BLOCK_A_BYTES; ++byte) {
                    if (bus.bytes[WramAddress7e((uint16_t)(FORMATION_BLOCK_A +
                            slot * BLOCK_A_BYTES + byte))] != block_a[source][byte]) {
                        fprintf(stderr, "formation block A mismatch pair %u/%u slot %u byte %u\n",
                                from, to, slot, byte);
                        free(bus.bytes);
                        return 1;
                    }
                }
                for (unsigned byte = 0u; byte < BLOCK_B_BYTES; ++byte) {
                    if (bus.bytes[WramAddress7e((uint16_t)(FORMATION_BLOCK_B +
                            slot * BLOCK_B_BYTES + byte))] != block_b[source][byte]) {
                        fprintf(stderr, "formation block B mismatch pair %u/%u slot %u byte %u\n",
                                from, to, slot, byte);
                        free(bus.bytes);
                        return 1;
                    }
                }
                for (unsigned byte = 0u; byte < STATE_BYTES; ++byte) {
                    if (bus.bytes[WramAddress7e((uint16_t)(FORMATION_STATE +
                            slot * STATE_BYTES + byte))] != state[source][byte]) {
                        fprintf(stderr, "formation state mismatch pair %u/%u slot %u byte %u\n",
                                from, to, slot, byte);
                        free(bus.bytes);
                        return 1;
                    }
                }
            }
            if (bus.multiply_count != 6u || cpu.stack != 0x1ff0u ||
                cpu.data_bank != 0u || cpu.x != (uint16_t)(from * STATE_BYTES + STATE_BYTES) ||
                cpu.y != (uint16_t)(to * STATE_BYTES + STATE_BYTES)) {
                fprintf(stderr, "formation swap return mismatch pair %u/%u mul=%u S=$%04X X=$%04X Y=$%04X\n",
                        from, to, bus.multiply_count, cpu.stack, cpu.x, cpu.y);
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    free(bus.bytes);
    printf("battle formation block swap: %u pairs passed (7/6/13-byte rows; six SNES multiply starts per pair)\n",
           checks);
    return 0;
}
