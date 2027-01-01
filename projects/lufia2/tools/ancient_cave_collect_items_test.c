#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/cave/ancient_cave.c"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, RECORD_BASE = 0x1000u, RECORD_STRIDE = 10u };

typedef struct Bus {
    uint8_t *bytes;
    uint16_t m7a;
    uint8_t m7b;
    bool m7a_high_next;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    const uint16_t reg = (uint16_t)address;
    const uint32_t product = (uint32_t)bus->m7a * bus->m7b;

    if (reg == 0x2134u) return (uint8_t)product;
    if (reg == 0x2135u) return (uint8_t)(product >> 8);
    if (reg == 0x2136u) return (uint8_t)(product >> 16);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    const uint16_t reg = (uint16_t)address;

    if (reg == 0x211bu) {
        if (bus->m7a_high_next)
            bus->m7a = (uint16_t)((bus->m7a & 0x00ffu) | ((uint16_t)value << 8));
        else
            bus->m7a = (uint16_t)((bus->m7a & 0xff00u) | value);
        bus->m7a_high_next = !bus->m7a_high_next;
    } else if (reg == 0x211cu) {
        bus->m7b = value;
    }
    bus->bytes[address & 0x00ffffffu] = value;
}

static void Put16(uint8_t *bytes, uint32_t address, uint16_t value) {
    bytes[address & 0x00ffffffu] = (uint8_t)value;
    bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}

static unsigned ItemClass(unsigned item) { return item % 6u; }

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;

    for (unsigned item = 0u; item < ITEM_RECORD_TABLE_BYTES / 2u; ++item) {
        const uint16_t record = (uint16_t)(RECORD_BASE + item * RECORD_STRIDE);
        const uint32_t table_entry = 0x96cf69u + item * 2u;
        const uint32_t record_address = 0x960000u | (ITEM_RECORD_TABLE + record);
        const unsigned kind = ItemClass(item);
        uint8_t flags = ITEM_FLAG_FIELD_USABLE;
        uint8_t flags2 = 0u;
        uint16_t price = 1000u;
        uint16_t use = 0u;

        if (kind == 1u) flags |= ITEM_FLAG_EXCLUDED;
        if (kind == 2u) flags2 |= ITEM_FLAG_EXCLUDED;
        if (kind == 3u) price = 2000u;
        if (kind == 5u) {
            price = 1999u;
            use = ITEM_USE_LIST_B;
        }
        Put16(bus.bytes, table_entry, record);
        bus.bytes[record_address + ITEM_RECORD_FLAGS] = flags;
        bus.bytes[record_address + ITEM_RECORD_FLAGS2] = flags2;
        Put16(bus.bytes, record_address + ITEM_RECORD_PRICE, price);
        Put16(bus.bytes, record_address + ITEM_RECORD_USE, use);
    }
    bus.bytes[CAVE_FLOOR_LONG] = 1u;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    CaveCollectItems(&memory, &cpu);

    unsigned checks = 0u;
    const uint16_t item_count = ITEM_RECORD_TABLE_BYTES / 2u;
    const uint16_t expected_a_end = (uint16_t)((item_count / 6u) * 2u +
                                               (item_count % 6u > 5u ? 2u : 0u));
    const uint16_t expected_b_end = (uint16_t)(CAVE_ITEM_LIST_B_BASE +
                                               (item_count / 6u) * 4u +
                                               (item_count % 6u > 0u ? 2u : 0u) +
                                               (item_count % 6u > 4u ? 2u : 0u));
    const uint32_t dp_list_a_end = CAVE_DP_LIST_A_END;
    const uint32_t dp_list_b_end = CAVE_DP_LIST_B_END;
    const uint32_t dp_price_limit = CAVE_DP_PRICE_LIMIT;
    if (bus.bytes[dp_list_a_end] != (uint8_t)expected_a_end ||
        bus.bytes[dp_list_a_end + 1u] != (uint8_t)(expected_a_end >> 8) ||
        bus.bytes[dp_list_b_end] != (uint8_t)expected_b_end ||
        bus.bytes[dp_list_b_end + 1u] != (uint8_t)(expected_b_end >> 8)) {
        fprintf(stderr, "item-list end mismatch: A=$%02X%02X B=$%02X%02X\n",
                bus.bytes[dp_list_a_end + 1u], bus.bytes[dp_list_a_end],
                bus.bytes[dp_list_b_end + 1u], bus.bytes[dp_list_b_end]);
        free(bus.bytes);
        return 1;
    }
    checks += 2u;

    for (unsigned item = 0u; item < ITEM_RECORD_TABLE_BYTES / 2u; ++item) {
        const unsigned kind = ItemClass(item);
        const bool valid = kind == 0u || kind == 4u || kind == 5u;
        const uint16_t list_base = kind == 5u ? 0u : CAVE_ITEM_LIST_B_BASE;
        const unsigned ordinal = kind == 5u
                                     ? item / 6u
                                     : (item / 6u) * 2u + (kind == 4u ? 1u : 0u);
        const uint32_t slot = 0x7f0000u | (uint32_t)(list_base + ordinal * 2u);
        const uint16_t expected_id = (uint16_t)item;

        if (!valid) continue;
        if (bus.bytes[slot] != (uint8_t)expected_id ||
            bus.bytes[slot + 1u] != (uint8_t)(expected_id >> 8)) {
            fprintf(stderr, "accepted item %u landed at unexpected list slot\n", item);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }

    if (bus.bytes[dp_price_limit] != 0xd0u ||
        bus.bytes[dp_price_limit + 1u] != 0x07u || cpu.stack != 0x1ff0u ||
        cpu.data_bank != ITEM_RECORD_BANK) {
        fprintf(stderr, "price limit or caller result state mismatch\n");
        free(bus.bytes);
        return 1;
    }
    checks += 3u;

    printf("ancient cave item filter: %u checks passed (466 synthetic records; field-use, exclusion, price boundary, list A/B and item IDs)\n",
           checks);
    free(bus.bytes);
    return 0;
}
