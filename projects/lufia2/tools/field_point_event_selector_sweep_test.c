#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    RECORDS = 0x7ef000u,
    EVENT_BASE = 0x7fd194u,
    EVENT_BASE_BANK = 0x7fd196u,
    EVENT_SLOT_TIMERS = 0x7fd18cu,
    EVENT_SLOT_POINTERS = 0x7fd134u,
    EVENT_SLOT_X = 0x7fd17cu,
    EVENT_SLOT_Y = 0x7fd184u,
    EVENT_SLOT_VARIABLES = 0x7fd15cu,
    BANK = 0x90u,
    BASE = 0x9000u,
    SCRIPT_OFFSET_BASE = 0x5000u,
};

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct XRoute {
    uint16_t x;
    uint8_t table_bank;
    uint16_t table_address;
    uint16_t list_address;
    uint16_t list_offset;
} XRoute;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8));
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}

static void SeedList(Bus *bus, uint16_t list) {
    for (unsigned key = 0u; key < 128u; ++key) {
        const uint32_t address = ((uint32_t)BANK << 16) |
            (uint16_t)(list + 3u * key);
        Write(bus, address, (uint8_t)key);
        Write16(bus, address + 1u,
            (uint16_t)(SCRIPT_OFFSET_BASE + 2u * key));
    }
    Write(bus, ((uint32_t)BANK << 16) | (uint16_t)(list + 384u), 0xffu);
}

int main(void) {
    static const XRoute routes[] = {
        {0x0000u, BANK, BASE, 0x9100u, 0x0100u},
        {0x000au, BANK, 0x900au, 0x9400u, 0x0400u},
        {0x8000u, (uint8_t)(BANK + 1u), BASE, 0x9700u, 0x0700u},
    };
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Write16(&bus, EVENT_BASE, BASE);
    Write(&bus, EVENT_BASE_BANK, BANK);
    for (unsigned i = 0u; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        const XRoute *route = &routes[i];
        Write16(&bus, ((uint32_t)route->table_bank << 16) |
            route->table_address, route->list_offset);
        SeedList(&bus, route->list_address);
    }

    unsigned checks = 0u;
    for (unsigned r = 0u; r < sizeof(routes) / sizeof(routes[0]); ++r) {
        for (unsigned selector = 0u; selector < 0xffu; ++selector) {
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x80u;
            cpu.data_bank = 0x7eu;
            cpu.stack = 0x1ff0u;
            cpu.accumulator_is_8_bit = 1u;
            cpu.index_is_8_bit = 0u;
            cpu.y = routes[r].x;

            for (unsigned slot = 0u; slot < 8u; ++slot)
                Write(&bus, EVENT_SLOT_TIMERS + slot, 0u);
            for (unsigned byte = 0u; byte < 3u; ++byte)
                Write(&bus, EVENT_SLOT_POINTERS + byte, 0u);
            Write16(&bus, RECORDS, 0x0100u);
            Write(&bus, RECORDS + 0x0100u, (uint8_t)selector);
            Write(&bus, RECORDS + 0x0101u, 5u);
            Write(&bus, RECORDS + 0x0102u, 6u);
            Write(&bus, RECORDS + 0x0103u, 0xffu);
            Write(&bus, DP_PROBE_X, 5u);
            Write(&bus, DP_PROBE_Y, 6u);

            const Lufia2ExecutionResult result =
                Lufia2FieldStartEventAtProbe(&memory, &cpu);
            const uint8_t expected_key = (uint8_t)(selector & 0x7fu);
            const uint16_t expected_script = (uint16_t)(0xe000u + 2u * expected_key);
            const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
                result.pc == 0x80e816u &&
                Read(&bus, EVENT_SLOT_TIMERS) == 0x81u &&
                Read16(&bus, EVENT_SLOT_POINTERS) == expected_script &&
                Read(&bus, EVENT_SLOT_POINTERS + 2u) == BANK &&
                Read(&bus, EVENT_SLOT_VARIABLES) == expected_key &&
                Read(&bus, EVENT_SLOT_X) == 5u &&
                Read(&bus, EVENT_SLOT_Y) == 6u &&
                cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
                cpu.stack == 0x1ff0u;
            if (!ok) {
                fprintf(stderr,
                    "selector sweep route=%u X=$%04X selector=$%02X key=$%02X result=%u/$%06X target=$%04X expected=$%04X timer=$%02X\n",
                    r, routes[r].x, selector, expected_key, result.flow,
                    result.pc, Read16(&bus, EVENT_SLOT_POINTERS), expected_script,
                    Read(&bus, EVENT_SLOT_TIMERS));
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    free(bus.bytes);
    printf("point-event selector integration: %u checks passed (all selector bytes across X=0/$000A/$8000, including pointer-bank rollover)\n",
        checks);
    return 0;
}
